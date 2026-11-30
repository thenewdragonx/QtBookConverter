#include "workcontrol.h"
#include "zip.h"
#include "inflate.h"
#include <QtEndian>
#include <array>
#include <stdexcept>
namespace qbc {
static void check(bool b){if(!b) throw std::runtime_error("Invalid or unsupported ZIP");}
// Таблица CRC32 вычисляется при компиляции, без динамической инициализации.
static constexpr auto crcTable=[] {std::array<quint32,256> t{};for(quint32 j=0;j<256;++j){auto c=j;for(int i=0;i<8;++i)c=(c>>1)^((0u-(c&1))*0xedb88320u);t[j]=c;}return t;}();
static quint32 crc(const QByteArray &b){quint32 c=~0u;for(unsigned char v:b){checkpoint();c=(c>>8)^crcTable[(c^v)&255u];}return ~c;}
static void w16(QByteArray &b,quint16 v){char p[2];qToLittleEndian(v,p);b.append(p,2);}
static void w32(QByteArray &b,quint32 v){char p[4];qToLittleEndian(v,p);b.append(p,4);}
QByteArray zip(const Entries &e){QByteArray b,d;auto keys=e.keys();keys.removeAll("mimetype");if(e.contains("mimetype"))keys.prepend("mimetype");check(keys.size()<65535);for(const auto &k:keys){auto n=k.toUtf8(),v=e.value(k);check(n.size()<65535 && b.size()+v.size()<500000000);quint32 off=b.size(),c=crc(v),s=v.size();w32(b,0x04034b50);w16(b,20);w16(b,0x800);w16(b,0);w16(b,0);w16(b,33);w32(b,c);w32(b,s);w32(b,s);w16(b,n.size());w16(b,0);b+=n;b+=v;w32(d,0x02014b50);w16(d,20);w16(d,20);w16(d,0x800);w16(d,0);w16(d,0);w16(d,33);w32(d,c);w32(d,s);w32(d,s);w16(d,n.size());for(int i=0;i<4;++i)w16(d,0);w32(d,0);w32(d,off);d+=n;}quint32 off=b.size();b+=d;w32(b,0x06054b50);w16(b,0);w16(b,0);w16(b,keys.size());w16(b,keys.size());w32(b,d.size());w32(b,off);w16(b,0);return b;}
Entries unzip(const QByteArray &b){
 auto r16=[&](qint64 p){check(p>=0&&p+2<=b.size());return qFromLittleEndian<quint16>(b.constData()+p);};
 auto r32=[&](qint64 p){check(p>=0&&p+4<=b.size());return qFromLittleEndian<quint32>(b.constData()+p);};
 qint64 end=b.size()-22;while(end>=0&&end>=b.size()-65557){if(r32(end)==0x06054b50&&end+22+r16(end+20)==b.size())break;--end;}
 check(end>=0&&end>=b.size()-65557);check(r16(end+4)==0&&r16(end+6)==0&&r16(end+8)==r16(end+10));
 qint64 p=r32(end+16),cd=p,total=0;check(p+r32(end+12)==end);Entries e;
 for(int i=0;i<r16(end+10);++i){checkpoint();check(p+46<=end&&r32(p)==0x02014b50);auto method=r16(p+10),flags=r16(p+8);check((method==0||method==8)&&!(flags&0x2041)&&r16(p+34)==0);
 qint64 s=r32(p+24),cs=r32(p+20),n=r16(p+28),off=r32(p+42),next=p+46+n+r16(p+30)+r16(p+32);check(next<=end&&off+30<=cd&&r32(off)==0x04034b50&&r16(off+8)==method&&r16(off+6)==flags);
 qint64 start=off+30+r16(off+26)+r16(off+28);check(start+cs<=cd&&s<=128*1024*1024&&total+s<=256*1024*1024);total+=s;
 auto name=QString::fromUtf8(b.mid(p+46,n));check(b.mid(off+30,r16(off+26))==b.mid(p+46,n)&&!e.contains(name));QByteArray v;
 if(method==0){check(s==cs);v=b.mid(start,s);}else{auto raw=inflateRaw(std::string_view(b.constData()+start,size_t(cs)),size_t(s));v=QByteArray(raw.data(),qsizetype(raw.size()));}
 check(crc(v)==r32(p+16));e.insert(name,v);p=next;}
 check(p==end);return e;}
}
