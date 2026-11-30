#include "workcontrol.h"
#include "navigation.h"
#include <QTextStream>
#include "imageformat.h"
#include <QtBookConverter/BookConverter.h>
#include "zip.h"
#include "mobi.h"
#include "kf8book.h"
#include "kf8writer.h"
#include "kf8.h"
#include "kf8chapters.h"
#include "kf8links.h"
#include "kf8anchors.h"
#include "kf8css.h"
#include "textformat.h"
#include "epubtoc.h"
#include <QFile>
#include <QSet>
#include <QFileInfo>
#include <QSaveFile>
#include <QDomDocument>
#include <QDir>
#include <QUrl>
#include <QUuid>
#include <QDateTime>
#include <stdexcept>
using namespace QtBookConverter;
namespace {
struct Resource { QString mime; QByteArray data; };
struct Chapter { QString title, html; };
struct Book { BookInfo info; QList<Chapter> chapters; QMap<QString,Resource> images; QString cover, description, publisher; QMap<QString,QByteArray> styles; std::vector<qbc::EpubTocItem> toc; };
void require(bool b,const char *s){if(!b)throw std::runtime_error(s);}
QByteArray load(const QString &p){QFile f(p);require(f.open(QIODevice::ReadOnly),"Cannot open input");require(f.size()<=128*1024*1024,"Input too large");auto data=f.read(128*1024*1024+1);require(data.size()<=128*1024*1024&&f.atEnd()&&f.error()==QFileDevice::NoError,"Input too large or read error");return data;}
QDomDocument xml(const QByteArray &b){require(b.size()<=64*1024*1024,"XML size limit");require(!b.contains("<!ENTITY"),"XML entities unsupported");QDomDocument d;require(bool(d.setContent(b)),"Invalid XML");return d;}
QString tag(const QDomElement &e){return e.tagName().section(':',-1).toLower();}
QDomElement child(const QDomElement &e,const QString &name){for(auto n=e.firstChildElement();!n.isNull();n=n.nextSiblingElement())if(tag(n)==name)return n;return {};}
void walk(const QDomElement &e,const QString &name,QStringList &out,unsigned depth=0){qbc::checkpoint();require(depth<128,"XML depth limit");if(tag(e)==name){out.append(e.text());return;}for(auto n=e.firstChildElement();!n.isNull();n=n.nextSiblingElement())walk(n,name,out,depth+1);}
QString esc(const QString &s){return s.toHtmlEscaped();}
QString resolve(const QString &base,const QString &href){auto u=QUrl(href);if(!u.isRelative()||href.startsWith('/'))return {};auto p=QUrl::fromPercentEncoding(href.section('#',0,0).section('?',0,0).toUtf8());if(p.isEmpty())return base;auto k=QDir::cleanPath(QFileInfo(base).path()+"/"+p);if(k.startsWith("./"))k.remove(0,2);if(k.startsWith("../")||k=="..")return {};return k;}
QString anchor(const QString &base,const QString &id){return "a"+QString::fromLatin1((base+"#"+id).toUtf8().toHex());}
// Преобразование целей EPUB в единое пространство идентификаторов.
void readNavigation(Book& b,const QDomElement& root,const QString& base,bool ncx,unsigned depth=0,unsigned nesting=0){
 require(nesting<128,"Navigation recursion limit");
 require(depth<65,"Navigation nesting limit");
 for(auto e=root.firstChildElement();!e.isNull();e=e.nextSiblingElement()){
  if(tag(e)==(ncx?"navpoint":"li")){
   auto link=child(e,ncx?"content":"a");auto label=ncx?child(child(e,"navlabel"),"text").text():link.text();
   auto href=link.attribute(ncx?"src":"href");auto key=resolve(base,href);bool valid=!href.isEmpty()&&!key.isEmpty();
   if(valid)b.toc.push_back({label.toStdString(),("text.xhtml#"+anchor(key,QUrl::fromPercentEncoding(href.section('#',1).toUtf8()))).toStdString(),depth});
   if(ncx)readNavigation(b,e,base,true,depth+(valid?1:0),nesting+1);else {auto list=child(e,"ol");if(!list.isNull())readNavigation(b,list,base,false,depth+(valid?1:0),nesting+1);}
  }
 }
}
void inferNavigation(Book& b){
 std::unordered_set<std::string> ids;std::vector<qbc::EpubTocItem> inferred;
 for(int i=0;i<b.chapters.size();++i){auto& c=b.chapters[i];auto d=xml(("<body>"+c.html+"</body>").toUtf8());unsigned previous=0;int count=0;int first=0;
 auto visit=[&](auto&& self,QDomElement e)->void{auto id=e.attribute("id");auto t=tag(e);if(qbc::heading(t.toStdString())){int level=t.mid(1).toInt();if(!first)first=level;unsigned depth=unsigned(std::max(0,level-first));depth=count?std::min(depth,previous+1):0;previous=depth;if(id.isEmpty()){do{id=QString("qbc-nav-%1-%2").arg(i).arg(++count);}while(ids.contains(id.toStdString())||c.html.contains(id));e.setAttribute("id",id);}else ++count;inferred.push_back({e.text().toStdString(),("text.xhtml#"+id).toStdString(),depth});}if(!id.isEmpty())ids.insert(id.toStdString());for(auto n=e.firstChildElement();!n.isNull();n=n.nextSiblingElement())self(self,n);};visit(visit,d.documentElement());
 QString html;for(auto n=d.documentElement().firstChild();!n.isNull();n=n.nextSibling()){QTextStream stream(&html,QIODevice::Append);n.save(stream,0);}c.html=html;
 }
 qbc::normalizeNavigation(b.toc,ids);if(b.toc.empty())b.toc=std::move(inferred);
}
QString imageId(const QString &key){return "i"+QString::fromLatin1(key.toUtf8().toHex());}
QString rasterMime(const QByteArray &data){auto m=qbc::imageMime({data.constData(),size_t(data.size())});return QString::fromLatin1(m.data(),qsizetype(m.size()));}
QString ext(const QString &mime){if(mime=="image/png")return ".png";if(mime=="image/jpeg")return ".jpg";if(mime=="image/gif")return ".gif";if(mime=="image/svg+xml")return ".svg";return {};}
QString render(const QDomNode &node,const Book &b,const QString &base,bool fbIn,bool fbOut,int depth=0){
 qbc::checkpoint();
 require(depth<128,"Markup nesting limit");if(node.isText()||node.isCDATASection())return esc(node.nodeValue());if(!node.isElement())return {};auto e=node.toElement();auto t=tag(e);if(t=="script"||t=="style"||t=="iframe"||t=="object")return {};
 QString inner;for(auto n=e.firstChild();!n.isNull();n=n.nextSibling())inner+=render(n,b,base,fbIn,fbOut,depth+1);
 QString id=e.attribute("id");if(id.isEmpty()&&t=="a")id=e.attribute("name");QString attrs=id.isEmpty()?QString():" id=\""+(fbOut?esc(id):anchor(base,id))+"\"";
 if(!fbOut){for(auto attr:{"class","style","align","colspan","rowspan","width","height"})if(e.hasAttribute(attr))attrs+=" "+QString::fromLatin1(attr)+"=\""+esc(e.attribute(attr))+"\"";}
 if(t=="image"||t=="img"){auto href=fbIn?e.attribute("l:href",e.attribute("xlink:href",e.attribute("href"))):e.attribute("src");auto key=fbIn?href.mid(1):resolve(base,href);if(!b.images.contains(key))return {};auto name=imageId(key);return fbOut?"<image l:href=\"#"+name+"\"/>":"<img"+attrs+" src=\""+name+ext(b.images.value(key).mime)+"\" alt=\""+esc(e.attribute("alt",e.attribute("title")))+"\"/>";}
 if(t=="a"){auto h=e.attribute("href",e.attribute("l:href",e.attribute("xlink:href")));QString target;QUrl u(h);if(fbOut&&h.startsWith('#'))target=h;else if(u.scheme()=="https"||u.scheme()=="http"||u.scheme()=="mailto")target=h;else if(u.isRelative()&&!h.isEmpty()){auto k=fbIn?base:resolve(base,h);if(!k.isEmpty())target="#"+anchor(k,QUrl::fromPercentEncoding(h.section('#',1).toUtf8()));}if(target.isEmpty())return id.isEmpty()?inner:(fbOut?"<p"+attrs+"/>"+inner:"<span"+attrs+">"+inner+"</span>");if(e.attribute("type")=="note"||e.attribute("role")=="doc-noteref"||e.attribute("epub:type").split(' ').contains("noteref"))attrs+=fbOut?" type=\"note\"":" role=\"doc-noteref\"";return "<a"+attrs+(fbOut?" l:href=\"":" href=\"")+esc(target)+"\">"+inner+"</a>";}
 // Сохраняем семантическую разметку; FB2 имеет более узкий набор тегов.
 if(t=="b")t="strong";else if(t=="emphasis"||t=="i"||t=="em")t=fbOut?"emphasis":"em";
 else if(t=="strikethrough"||t=="s"||t=="del")t=fbOut?"strikethrough":"s";
 else if(t=="empty-line"||t=="br")return fbOut?"<empty-line/>":"<br/>";
 else if(t=="title"||qbc::heading(t.toStdString()))return fbOut?"<p"+attrs+"><strong>"+esc(e.text())+"</strong></p>":"<"+(t=="title"?QString("h2"):t)+attrs+">"+(t=="title"?esc(e.text()):inner)+"</"+(t=="title"?QString("h2"):t)+">";
 else if(t=="section"||t=="div"||t=="body"||t=="article")return fbOut?(attrs.isEmpty()?inner:"<p"+attrs+"/>"+inner):"<div"+attrs+">"+inner+"</div>";
 else if(t=="cite")t=fbOut?"cite":"blockquote";
 else if(t=="subtitle")t=fbOut?"subtitle":"h3";
 else if(fbOut&&t=="blockquote")return "<cite><p>"+esc(e.text())+"</p></cite>";
 else if(fbOut&&(t=="ul"||t=="ol")){QString out;int number=0;for(auto item=e.firstChildElement();!item.isNull();item=item.nextSiblingElement())if(tag(item)=="li")out+="<p>"+(t=="ol"?QString::number(++number)+". ":QString::fromUtf8("• "))+esc(item.text())+"</p>";return out;}
 else if(fbOut&&(t=="thead"||t=="tbody"||t=="tfoot"))return inner;
 else if(fbOut&&(t=="span"||t=="u")){auto flags=qbc::inlineEmphasis(e.attribute("style").toStdString());if(flags.strike)inner="<strikethrough>"+inner+"</strikethrough>";if(flags.italic)inner="<emphasis>"+inner+"</emphasis>";if(flags.bold)inner="<strong>"+inner+"</strong>";return inner;}
 else if(!qbc::formatTag(t.toStdString(),fbOut))return inner;
 if(fbOut&&(t=="td"||t=="th")){for(auto attr:{"colspan","rowspan","align"})if(e.hasAttribute(attr))attrs+=" "+QString::fromLatin1(attr)+"=\""+esc(e.attribute(attr))+"\"";}

 return "<"+t+attrs+">"+inner+"</"+t+">";
}
Book read(const QString &path,Format f){Book b;auto data=load(path);if(f==Format::Mobi||f==Format::Azw){try{auto view=std::string_view(data.constData(),size_t(data.size()));if(qbc::kf8HeaderRecord(view)!=UINT32_MAX){auto candidate=qbc::readKf8Book(view);for(auto& chapter:candidate.chapters){auto d=xml(QByteArray(chapter.data(),qsizetype(chapter.size())));require(!child(d.documentElement(),"body").isNull(),"KF8 requires XHTML body");}f=Format::Azw3;}}catch(const std::runtime_error&){/* Attempt legacy MOBI reader below. */}}if(f==Format::Fb2){auto d=xml(data);auto r=d.documentElement();require(tag(r)=="fictionbook","Not FB2");auto t=child(child(r,"description"),"title-info");auto pub=child(child(r,"description"),"publish-info");b.info.isbn=child(pub,"isbn").text();b.info.date=child(pub,"year").text();auto seq=child(pub,"sequence");if(seq.isNull())seq=child(t,"sequence");b.info.series=seq.attribute("name");b.info.seriesIndex=seq.attribute("number");walk(t,"genre",b.info.subjects);b.info.title=child(t,"book-title").text();b.info.language=child(t,"lang").text();b.description=child(t,"annotation").text();b.publisher=child(child(child(r,"description"),"publish-info"),"publisher").text();b.info.identifier=child(child(child(r,"description"),"document-info"),"id").text();for(auto a=t.firstChildElement();!a.isNull();a=a.nextSiblingElement())if(tag(a)=="author"){QStringList parts;for(auto k:{"first-name","middle-name","last-name","nickname"}){auto s=child(a,k).text();if(!s.isEmpty())parts<<s;}b.info.authors<<parts.join(' ');}for(auto n=r.firstChildElement();!n.isNull();n=n.nextSiblingElement())if(tag(n)=="binary"&&!ext(n.attribute("content-type")).isEmpty()){auto mime=n.attribute("content-type");auto decoded=QByteArray::fromBase64Encoding(n.text().toLatin1(),QByteArray::AbortOnBase64DecodingErrors);require(bool(decoded),"Invalid image base64");require(mime=="image/svg+xml"||rasterMime(decoded.decoded)==mime,"Image MIME mismatch");require(!n.attribute("id").isEmpty()&&!b.images.contains(n.attribute("id")),"Duplicate or empty image ID");b.images.insert(n.attribute("id"),{mime,decoded.decoded});}auto cover=child(child(t,"coverpage"),"image");b.cover=cover.attribute("l:href",cover.attribute("xlink:href")).mid(1);for(auto n=r.firstChildElement();!n.isNull();n=n.nextSiblingElement())if(tag(n)=="body"){for(auto sec=n.firstChildElement();!sec.isNull();sec=sec.nextSiblingElement())if(tag(sec)=="section")b.chapters.append({child(sec,"title").text(),render(sec,b,"fb2",true,false)});}}
 else if(f==Format::Epub){auto z=qbc::unzip(data);require(!z.contains("META-INF/encryption.xml"),"Encrypted EPUB unsupported");auto c=xml(z.value("META-INF/container.xml"));auto p=child(child(c.documentElement(),"rootfiles"),"rootfile").attribute("full-path");auto d=xml(z.value(p));auto r=d.documentElement(),m=child(r,"metadata");b.info.title=child(m,"title").text();b.info.language=child(m,"language").text();b.info.identifier=child(m,"identifier").text();for(auto e=m.firstChildElement();!e.isNull();e=e.nextSiblingElement())if(tag(e)=="identifier"&&!r.attribute("unique-identifier").isEmpty()&&e.attribute("id")==r.attribute("unique-identifier"))b.info.identifier=e.text();b.description=child(m,"description").text();b.publisher=child(m,"publisher").text();walk(m,"creator",b.info.authors);walk(m,"subject",b.info.subjects);b.info.date=child(m,"date").text();b.info.rights=child(m,"rights").text();for(auto e=m.firstChildElement();!e.isNull();e=e.nextSiblingElement()){if(tag(e)=="identifier"&&e.text().startsWith("urn:isbn:",Qt::CaseInsensitive))b.info.isbn=e.text().mid(9);if(e.attribute("name")=="calibre:series")b.info.series=e.attribute("content");if(e.attribute("name")=="calibre:series_index")b.info.seriesIndex=e.attribute("content");if(e.attribute("property")=="belongs-to-collection")b.info.series=e.text();if(e.attribute("property")=="group-position")b.info.seriesIndex=e.text();}QString coverId;for(auto n=m.firstChildElement();!n.isNull();n=n.nextSiblingElement())if(n.attribute("name")=="cover")coverId=n.attribute("content");QString navPath,ncxPath;QMap<QString,QString> manifest;for(auto n=child(r,"manifest").firstChildElement();!n.isNull();n=n.nextSiblingElement()){auto key=resolve(p,n.attribute("href"));require(!key.isEmpty()&&!n.attribute("id").isEmpty()&&!manifest.contains(n.attribute("id")),"Invalid EPUB manifest item");manifest.insert(n.attribute("id"),key);if(n.attribute("properties").split(' ').contains("nav"))navPath=key;if(n.attribute("media-type")=="application/x-dtbncx+xml")ncxPath=key;auto mime=n.attribute("media-type");if(!ext(mime).isEmpty()&&z.contains(key)){auto bytes=z.value(key);require(mime=="image/svg+xml"||rasterMime(bytes)==mime,"Image MIME mismatch");b.images.insert(key,{mime,bytes});if(n.attribute("properties").split(' ').contains("cover-image")||n.attribute("id")==coverId)b.cover=key;}}for(auto n=child(r,"spine").firstChildElement();!n.isNull();n=n.nextSiblingElement()){auto key=manifest.value(n.attribute("idref"));require(!key.isEmpty(),"Missing spine item");auto chapter=xml(z.value(key));auto body=child(chapter.documentElement(),"body");require(!body.isNull(),"Missing EPUB XHTML body");auto title=child(child(chapter.documentElement(),"head"),"title").text();b.chapters.append({title,"<div id=\""+anchor(key,{})+"\">"+render(body,b,key,false,false)+"</div>"});}if(!navPath.isEmpty()&&z.contains(navPath)){auto nd=xml(z.value(navPath));auto nodes=nd.elementsByTagName("nav");for(int j=0;j<nodes.size();++j){auto e=nodes.at(j).toElement();if(e.attribute("epub:type").split(' ').contains("toc")){readNavigation(b,child(e,"ol"),navPath,false);break;}}}if(b.toc.empty()&&!ncxPath.isEmpty()&&z.contains(ncxPath)){auto nd=xml(z.value(ncxPath));readNavigation(b,child(nd.documentElement(),"navmap"),ncxPath,true);}}
 else if(f==Format::Azw3){auto k=qbc::readKf8Book({data.constData(),size_t(data.size())});std::vector<std::string> tocIds;try{qbc::restoreKf8Anchors(k.chapters,k.locations,k.toc,&tocIds);}catch(const std::runtime_error&){/* Keep original chapters for unsupported markup. */}auto str=[](const std::string& v){return QString::fromUtf8(v.data(),qsizetype(v.size()));};b.info.title=str(k.title);b.info.isbn=str(k.isbn);b.info.date=str(k.date);b.info.rights=str(k.rights);b.info.identifier=str(k.identifier);b.info.language=str(k.language);for(const auto& s:k.subjects)b.info.subjects<<str(s);b.description=str(k.description);b.publisher=str(k.publisher);for(auto& a:k.authors)b.info.authors<<str(a);QMap<uint32_t,QString> keys;for(size_t i=0;i<k.images.size();++i){auto& v=k.images[i];if(v.empty())continue;QByteArray r(v.data(),qsizetype(v.size()));QString mime=rasterMime(r);if(mime.isEmpty())continue;auto key=QString::number(qulonglong(i+1))+ext(mime);keys.insert(uint32_t(i+1),key);b.images.insert(key,{mime,r});if(i==k.cover)b.cover=key;}int chapterNumber=0;for(auto& v:k.chapters){auto base=QString("kf8-%1.xhtml").arg(++chapterNumber);auto d=xml(QByteArray(v.data(),qsizetype(v.size())));auto body=child(d.documentElement(),"body");require(!body.isNull(),"KF8 requires XHTML body");auto links=d.elementsByTagName("link");for(int i=0;i<links.size();++i){auto e=links.at(i).toElement();if(e.attribute("rel")!="stylesheet")continue;auto uri=e.attribute("href").toUtf8();auto idx=qbc::kindleFlow({uri.constData(),size_t(uri.size())});if(idx&&*idx>0&&*idx<k.flows.size()){auto &css=k.flows[*idx];b.styles.insert(QString("flow-%1.css").arg(*idx),QByteArray(css.data(),qsizetype(css.size())));}}auto imgs=d.elementsByTagName("img");for(int i=0;i<imgs.size();++i){auto e=imgs.at(i).toElement();auto uri=e.attribute("src").toUtf8();auto idx=qbc::kindleEmbed({uri.constData(),size_t(uri.size())});if(idx&&keys.contains(*idx))e.setAttribute("src",keys.value(*idx));}b.chapters.append({child(child(d.documentElement(),"head"),"title").text(),"<div id=\""+anchor(base,{})+"\">"+render(body,b,base,false,false)+"</div>"});} for(size_t j=0;j<k.toc.size();++j){auto& e=k.toc[j];if(!e.target||e.target->chapter>=k.chapters.size()){b.toc.clear();break;}auto base=QString("kf8-%1.xhtml").arg(qulonglong(e.target->chapter+1));auto id=j<tocIds.size()?str(tocIds[j]):QString();auto href="text.xhtml#"+anchor(base,id);b.toc.push_back({e.title,href.toStdString(),e.depth});} QSet<uint32_t> pending; QSet<QString> done; while(true){for(auto it=b.styles.begin();it!=b.styles.end();++it){if(done.contains(it.key()))continue;done.insert(it.key());auto raw=it.value();auto rewritten=qbc::rewriteKf8Css({raw.constData(),size_t(raw.size())},[&](std::string_view uri)->std::optional<std::string>{if(auto n=qbc::kindleEmbed(uri);n&&keys.contains(*n)){auto key=keys.value(*n);return (imageId(key)+ext(b.images.value(key).mime)).toStdString();}if(auto n=qbc::kindleFlow(uri);n&&*n>0&&*n<k.flows.size()&&uri.find("mime=text/css")!=uri.npos){pending.insert(*n);return QString("flow-%1.css").arg(*n).toStdString();}return {};});it.value()=QByteArray(rewritten.data(),qsizetype(rewritten.size()));}bool added=false;for(auto n:pending){auto key=QString("flow-%1.css").arg(n);if(!b.styles.contains(key)){auto &css=k.flows[n];b.styles.insert(key,QByteArray(css.data(),qsizetype(css.size())));added=true;}}pending.clear();if(!added)break;}}
 else if(f==Format::Mobi||f==Format::Azw){auto m=qbc::readMobi(data);b.info.title=m.title;b.info.isbn=m.isbn;b.info.date=m.date;b.info.rights=m.rights;b.info.identifier=m.identifier.isEmpty()?m.asin:m.identifier;b.info.language=m.language;b.info.subjects=m.subjects;b.info.authors=m.authors;b.description=m.description;b.publisher=m.publisher;auto d=xml(m.html);for(int i=0;i<m.images.size();++i){auto r=m.images[i];if(r.isEmpty())continue;QString mime=rasterMime(r);if(mime.isEmpty())continue;auto key=QString::number(i+1)+ext(mime);b.images.insert(key,{mime,r});if(i==m.cover)b.cover=key;}auto imgs=d.elementsByTagName("img");for(int i=0;i<imgs.size();++i){auto e=imgs.at(i).toElement();bool ok=false;int idx=e.attribute("recindex").toInt(&ok);if(ok&&idx>0&&idx<=m.images.size()){for(auto it=b.images.cbegin();it!=b.images.cend();++it)if(it.key().section('.',0,0)==QString::number(idx)){e.setAttribute("src",it.key());break;}}}auto body=child(d.documentElement(),"body");require(!body.isNull(),"MOBI requires well-formed XHTML body in this version");b.chapters.append({m.title,render(body,b,"mobi",false,false)});}
 else throw std::runtime_error("Input codec not implemented");require(!b.chapters.isEmpty(),"No supported chapters");inferNavigation(b);return b;}
// The internal renderer uses globally namespaced IDs and fragment-only links.
QByteArray writeAzw3(const Book& b){
 qbc::Kf8WriteInput k;
 k.title=b.info.title.toStdString();k.isbn=b.info.isbn.toStdString();k.date=b.info.date.toStdString();k.rights=b.info.rights.toStdString();k.identifier=b.info.identifier.toStdString();k.language=b.info.language.toStdString();for(const auto& s:b.info.subjects)k.subjects.push_back(s.toStdString());k.publisher=b.publisher.toStdString();k.description=b.description.toStdString();
 for(const auto& a:b.info.authors)k.authors.push_back(a.toStdString());
 QMap<QString,int> owners;QStringList paths;
 for(int i=0;i<b.chapters.size();++i){
  paths.append(QString("chapter-%1.xhtml").arg(i+1));
  auto d=xml(("<body>"+b.chapters[i].html+"</body>").toUtf8());
  auto collect=[&](auto&& self,const QDomElement& e)->void{auto id=e.attribute("id");if(!id.isEmpty()){require(!owners.contains(id),"Duplicate book anchor");owners.insert(id,i);}for(auto n=e.firstChildElement();!n.isNull();n=n.nextSiblingElement())self(self,n);};collect(collect,d.documentElement());
 }
 QString styles;
 for(auto it=b.styles.cbegin();it!=b.styles.cend();++it){k.cssPaths.push_back(it.key().toStdString());k.css.push_back(it.value().toStdString());styles+="<link rel=\"stylesheet\" type=\"text/css\" href=\""+esc(it.key())+"\"/>";}
 for(auto it=b.images.cbegin();it!=b.images.cend();++it){if(it.key()==b.cover)k.cover=int(k.images.size());k.imagePaths.push_back((imageId(it.key())+ext(it.value().mime)).toStdString());k.images.push_back(it.value().data.toStdString());}
 for(int i=0;i<b.chapters.size();++i){
  const auto& c=b.chapters[i];auto d=xml(("<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>"+esc(c.title.isEmpty()?b.info.title:c.title)+"</title>"+styles+"</head><body>"+c.html+"</body></html>").toUtf8());
  auto links=d.elementsByTagName("a");for(int j=0;j<links.size();++j){auto e=links.at(j).toElement();auto h=e.attribute("href");if(h.startsWith('#')&&owners.contains(h.mid(1)))e.setAttribute("href",paths[owners.value(h.mid(1))]+h);}
  k.chapterPaths.push_back(paths[i].toStdString());k.chapters.push_back(d.toByteArray(-1).toStdString());
 }
 // Generated anchor IDs are ASCII and unique; locate the opening tag in serialized XHTML.
 for(const auto& t:b.toc){auto href=QString::fromStdString(t.href);auto id=href.section('#',1);if(!owners.contains(id)){k.toc.clear();break;}auto i=owners.value(id);auto needle=" id=\""+id.toStdString()+"\"";auto p=k.chapters[i].find(needle);if(p==std::string::npos){k.toc.clear();break;}p=k.chapters[i].rfind('<',p);if(p==std::string::npos||p>UINT32_MAX){k.toc.clear();break;}k.toc.push_back({t.title,uint32_t(i),uint32_t(p),t.depth});}
 if(k.toc.empty())for(int i=0;i<b.chapters.size();++i)k.toc.push_back({(b.chapters[i].title.isEmpty()?QString("Chapter %1").arg(i+1):b.chapters[i].title).toStdString(),uint32_t(i),0,0});
 return QByteArray::fromStdString(qbc::writeKf8Container(k));
}
QByteArray write(Book b,Format f){
 // Не теряем SVG молча: для Kindle необходим отдельный растровый преобразователь.
 if(f==Format::Mobi||f==Format::Azw||f==Format::Azw3)for(const auto &r:b.images)require(r.mime!="image/svg+xml","SVG requires rasterization for Kindle formats");
if(b.info.title.isEmpty())b.info.title="Untitled";if(b.info.language.isEmpty())b.info.language="und";if(b.info.identifier.isEmpty())b.info.identifier=QUuid::createUuid().toString(QUuid::WithoutBraces);auto title=esc(b.info.title),lang=esc(b.info.language),id=esc(b.info.identifier);
 if(f==Format::Azw3)return writeAzw3(b);
 if(f==Format::Fb2){QString a,sections,binaries;for(auto &s:b.info.authors)a+="<author><nickname>"+esc(s)+"</nickname></author>";if(a.isEmpty())a="<author><nickname>Unknown</nickname></author>";Book mapped;for(auto it=b.images.cbegin();it!=b.images.cend();++it){auto name=imageId(it.key());mapped.images.insert(name+ext(it.value().mime),it.value());binaries+="<binary id=\""+imageId(name+ext(it.value().mime))+"\" content-type=\""+it.value().mime+"\">"+QString::fromLatin1(it.value().data.toBase64())+"</binary>";}for(auto &c:b.chapters){auto d=xml(("<body>"+c.html+"</body>").toUtf8());sections+="<section>"+(c.title.isEmpty()?QString():"<title><p>"+esc(c.title)+"</p></title>")+render(d.documentElement(),mapped,"text.xhtml",false,true)+"</section>";}QString cover;if(b.images.contains(b.cover)){auto name=imageId(b.cover)+ext(b.images.value(b.cover).mime);cover="<coverpage><image l:href=\"#"+imageId(name)+"\"/></coverpage>";}return ("<?xml version=\"1.0\" encoding=\"UTF-8\"?><FictionBook xmlns=\"http://www.gribuser.ru/xml/fictionbook/2.0\" xmlns:l=\"http://www.w3.org/1999/xlink\"><description><title-info><genre>unrecognised</genre>"+a+"<book-title>"+title+"</book-title>"+(b.description.isEmpty()?QString():"<annotation><p>"+esc(b.description)+"</p></annotation>")+cover+"<lang>"+lang+"</lang></title-info><document-info><author><nickname>QtBookConverter</nickname></author><date>"+QDate::currentDate().toString(Qt::ISODate)+"</date><id>"+id+"</id><version>1.0</version></document-info>"+((b.publisher.isEmpty()&&b.info.date.isEmpty()&&b.info.isbn.isEmpty()&&b.info.series.isEmpty())?QString():"<publish-info>"+(b.publisher.isEmpty()?QString():"<publisher>"+esc(b.publisher)+"</publisher>")+(b.info.date.isEmpty()?QString():"<year>"+esc(b.info.date.left(4))+"</year>")+(b.info.isbn.isEmpty()?QString():"<isbn>"+esc(b.info.isbn)+"</isbn>")+(b.info.series.isEmpty()?QString():"<sequence name=\""+esc(b.info.series)+"\""+(b.info.seriesIndex.isEmpty()?QString():" number=\""+esc(b.info.seriesIndex)+"\"")+"/>")+"</publish-info>")+"</description><body>"+sections+"</body>"+binaries+"</FictionBook>").toUtf8();}
 if(f==Format::Mobi||f==Format::Azw){qbc::Mobi m{b.info.title,b.info.authors,b.description,b.publisher,{}};m.identifier=b.info.identifier;m.isbn=b.info.isbn;m.date=b.info.date;m.rights=b.info.rights;m.language=b.info.language;m.subjects=b.info.subjects;QString html="<html><head><title>"+title+"</title></head><body>";for(auto &c:b.chapters)html+=c.html;html+="</body></html>";auto d=xml(html.toUtf8());QMap<QString,int> indices;for(auto it=b.images.cbegin();it!=b.images.cend();++it){indices.insert(imageId(it.key())+ext(it.value().mime),m.images.size()+1);if(it.key()==b.cover)m.cover=m.images.size();m.images.append(it.value().data);}auto imgs=d.elementsByTagName("img");for(int i=0;i<imgs.size();++i){auto e=imgs.at(i).toElement();int idx=indices.value(e.attribute("src"));if(idx){e.setAttribute("recindex",QString::number(idx));e.removeAttribute("src");}}m.html=d.toByteArray();return qbc::writeMobi(m);}
 require(f==Format::Epub,"Output codec not implemented");qbc::Entries z;z["mimetype"]="application/epub+zip";z["META-INF/container.xml"]="<container xmlns=\"urn:oasis:names:tc:opendocument:xmlns:container\" version=\"1.0\"><rootfiles><rootfile full-path=\"EPUB/book.opf\" media-type=\"application/oebps-package+xml\"/></rootfiles></container>";auto navigationItems=b.toc;QString head="<html xmlns=\"http://www.w3.org/1999/xhtml\" xmlns:epub=\"http://www.idpf.org/2007/ops\" xml:lang=\""+lang+"\" lang=\""+lang+"\"><head><title>"+title+"</title></head><body>",content,manifest;int i=0;for(auto &c:b.chapters){auto n=QString::number(++i);content+="<section id=\"chapter"+n+"\">"+c.html+"</section>";if(b.toc.empty())navigationItems.push_back({(c.title.isEmpty()?"Chapter "+n:c.title).toStdString(),("text.xhtml#chapter"+n).toStdString(),0});}for(auto it=b.images.cbegin();it!=b.images.cend();++it){auto name=imageId(it.key()),href=name+ext(it.value().mime);z["EPUB/"+href]=it.value().data;manifest+="<item id=\""+name+"\" href=\""+href+"\" media-type=\""+it.value().mime+"\""+(it.key()==b.cover?" properties=\"cover-image\"":"")+"/>";}for(auto it=b.styles.cbegin();it!=b.styles.cend();++it){z["EPUB/"+it.key()]=it.value();manifest+="<item id=\"css-"+imageId(it.key())+"\" href=\""+it.key()+"\" media-type=\"text/css\"/>";head.replace("</head>","<link rel=\"stylesheet\" type=\"text/css\" href=\""+it.key()+"\"/></head>");}z["EPUB/text.xhtml"]=(head+content+"</body></html>").toUtf8();auto nav=qbc::epubNavigation(navigationItems,b.info.identifier.toStdString(),b.info.title.toStdString());z["EPUB/toc.ncx"]=QByteArray::fromStdString(nav.ncx);z["EPUB/nav.xhtml"]=(head+"<nav epub:type=\"toc\"><h1>Contents</h1>"+QString::fromStdString(nav.list)+"</nav></body></html>").toUtf8();QString extra;auto dc=[&](const QString& key,const QString& value){if(!value.isEmpty())extra+="<dc:"+key+">"+esc(value)+"</dc:"+key+">";};dc("date",b.info.date);dc("rights",b.info.rights);if(!b.info.isbn.isEmpty())dc("identifier","urn:isbn:"+b.info.isbn);for(const auto& s:b.info.subjects)dc("subject",s);if(!b.info.series.isEmpty()){extra+="<meta property=\"belongs-to-collection\" id=\"series\">"+esc(b.info.series)+"</meta>";if(!b.info.seriesIndex.isEmpty())extra+="<meta refines=\"#series\" property=\"group-position\">"+esc(b.info.seriesIndex)+"</meta>";}QString a;for(auto &s:b.info.authors)a+="<dc:creator>"+esc(s)+"</dc:creator>";z["EPUB/book.opf"]=("<package xmlns=\"http://www.idpf.org/2007/opf\" version=\"3.0\" unique-identifier=\"id\"><metadata xmlns:dc=\"http://purl.org/dc/elements/1.1/\"><dc:identifier id=\"id\">"+id+"</dc:identifier><dc:title>"+title+"</dc:title><dc:language>"+lang+"</dc:language>"+a+extra+"<dc:description>"+esc(b.description)+"</dc:description><dc:publisher>"+esc(b.publisher)+"</dc:publisher><meta property=\"dcterms:modified\">"+QDateTime::currentDateTimeUtc().toString("yyyy-MM-ddTHH:mm:ssZ")+"</meta></metadata><manifest><item id=\"text\" href=\"text.xhtml\" media-type=\"application/xhtml+xml\"/><item id=\"nav\" href=\"nav.xhtml\" media-type=\"application/xhtml+xml\" properties=\"nav\"/><item id=\"ncx\" href=\"toc.ncx\" media-type=\"application/x-dtbncx+xml\"/>"+manifest+"</manifest><spine toc=\"ncx\"><itemref idref=\"text\"/></spine></package>").toUtf8();return qbc::zip(z);}

}
static Format extensionFormat(const QString &p){auto s=QFileInfo(p).suffix().toLower();if(s=="epub")return Format::Epub;if(s=="fb2")return Format::Fb2;if(s=="djvu"||s=="djv")return Format::Djvu;if(s=="mobi")return Format::Mobi;if(s=="azw")return Format::Azw;if(s=="azw3")return Format::Azw3;return Format::Auto;}
// Определение входного формата по содержимому; расширение AZW уточняет MOBI.
Format BookConverter::detectFormat(const QString &p){
 QFile file(p);
 if(!file.open(QIODevice::ReadOnly))return extensionFormat(p);
 if(file.size()>128*1024*1024)return Format::Auto;
 const auto data=file.read(128*1024*1024+1);
 if(data.size()>128*1024*1024||!file.atEnd()||file.error()!=QFileDevice::NoError)return Format::Auto;
 try {
  if(data.startsWith("AT&TFORM"))return Format::Djvu;
  if(data.size()>=78 && data.mid(60,8)=="BOOKMOBI"){
   if(qbc::kf8HeaderRecord({data.constData(),size_t(data.size())})!=UINT32_MAX)return Format::Azw3;
   return extensionFormat(p)==Format::Azw?Format::Azw:Format::Mobi;
  }
  if(data.startsWith("PK")){
   const auto entries=qbc::unzip(data);
   if(entries.value("mimetype")=="application/epub+zip" && entries.contains("META-INF/container.xml"))return Format::Epub;
   return Format::Auto;
  }
  if(tag(xml(data).documentElement())=="fictionbook")return Format::Fb2;
 }catch(const qbc::Cancelled&){throw;}catch(const std::exception&){}
 return Format::Auto;
}
bool BookConverter::supported(Format f){return f==Format::Epub||f==Format::Fb2||f==Format::Mobi||f==Format::Azw||f==Format::Azw3;}
ExtendedResult BookConverter::convertEx(const Options &o,const Progress &progress){
 using E=ErrorCode;
 qbc::WorkControl control(progress);
 E stage=E::InternalError;
 auto fail=[](E code,const char *message){return ExtendedResult{code,QString::fromUtf8(message)};};
 auto tick=[&](int n){stage=E::InternalError;return !progress||progress(n);};
 auto cancelled=[&]{return fail(E::Cancelled,"Conversion cancelled");};
 try {
  if(!tick(0))return cancelled();
  if(o.input.isEmpty()||o.output.isEmpty())return fail(E::InvalidArgument,"Empty input or output path");
  QFileInfo in(o.input),out(o.output);
  if(in.absoluteFilePath()==out.absoluteFilePath()||(out.exists()&&!in.canonicalFilePath().isEmpty()&&in.canonicalFilePath()==out.canonicalFilePath()))return fail(E::InvalidArgument,"Input equals output");
  if(!in.isFile()||!in.isReadable())return fail(E::InputError,"Cannot read input");
  if(out.exists()&&!o.overwrite)return fail(E::OutputExists,"Output exists");
  control.phase=0;
  stage=E::DecodeError;
  auto from=o.from==Format::Auto?detectFormat(o.input):o.from;
  auto to=o.to==Format::Auto?extensionFormat(o.output):o.to;
  if(from==Format::Auto)return fail(E::DecodeError,"Unrecognized input format");
  if(!supported(from)||!supported(to))return fail(E::Unsupported,"Codec not implemented");
  if(!tick(10))return cancelled();
  control.phase=10;control.count=0;
  stage=E::DecodeError;
  auto book=read(o.input,from);
  if(o.metadataOverride){book.info=*o.metadataOverride;book.description=book.info.description;book.publisher=book.info.publisher;}
  if(!tick(50))return cancelled();
  control.phase=50;control.count=0;
  stage=E::EncodeError;
  auto bytes=write(std::move(book),to);
  if(!tick(85))return cancelled();
  stage=E::OutputError;
  QSaveFile f(o.output);f.setDirectWriteFallback(false);
  if(!f.open(QIODevice::WriteOnly))return fail(E::OutputError,"Cannot write output");
  for(qsizetype pos=0;pos<bytes.size();){auto n=qMin<qsizetype>(65536,bytes.size()-pos);if(f.write(bytes.constData()+pos,n)!=n)return fail(E::OutputError,"Cannot write output");pos+=n;}
  if(!tick(95))return cancelled();
  stage=E::OutputError;
  if(!o.overwrite&&QFileInfo::exists(o.output))return fail(E::OutputExists,"Output exists");
  if(!f.commit())return fail(E::OutputError,"Cannot save output");
  // После commit отмена невозможна; исключение наблюдателя не меняет результат.
  try {if(progress)progress(100);}catch(...){}
  return {};
 }catch(const qbc::Cancelled&){return cancelled();}
 catch(const std::bad_alloc&){return fail(E::InternalError,"Out of memory");}
 catch(const std::exception &e){return fail(stage,e.what());}
 catch(...){return fail(E::InternalError,"Unknown error");}
}
Result BookConverter::convert(const Options &o){auto r=convertEx(o);return {r.success(),r.error};}
Result BookConverter::metadata(const QString &p,BookInfo &i){try{auto b=read(p,detectFormat(p));i=b.info;i.description=b.description;i.publisher=b.publisher;return {true,{}};}catch(const std::exception &e){return {false,QString::fromUtf8(e.what())};}}
