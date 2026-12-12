#include <iostream>
#include <regex>
#include <string>
std::string fold(std::string s){std::regex r("1'b([01])\\s*([&|^])\\s*1'b([01])");std::smatch m;while(std::regex_search(s,m,r)){int a=m[1].str()=="1",b=m[3].str()=="1";char op=m[2].str()[0];int v=op=='&'?(a&b):op=='|'?(a|b):(a^b);s.replace(m.position(),m.length(),std::string("1'b")+char('0'+v));}return s;}
int main(int argc,char**argv){if(argc>1)return fold("assign y = 1'b1 & 1'b0;")!="assign y = 1'b0;";std::string s;while(std::getline(std::cin,s))std::cout<<fold(s)<<"\n";}