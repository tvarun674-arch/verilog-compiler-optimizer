#include <algorithm>
#include <chrono>
#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
using namespace std;
vector<string> lex(const string& s){vector<string> t;for(size_t i=0;i<s.size();){unsigned char c=s[i];if(isspace(c)){++i;continue;}if(s.compare(i,2,"//")==0){while(i<s.size()&&s[i]!='\n')++i;continue;}if(s.compare(i,2,"/*")==0){auto j=s.find("*/",i+2);if(j==string::npos)throw runtime_error("unterminated comment");i=j+2;continue;}if(s.compare(i,4,"1'b0")==0||s.compare(i,4,"1'b1")==0){t.push_back(s.substr(i,4));i+=4;continue;}if(isalpha(c)||c=='_'){size_t a=i++;while(i<s.size()&&(isalnum((unsigned char)s[i])||s[i]=='_'))++i;t.push_back(s.substr(a,i-a));continue;}if(string("();,=~&|^").find(c)!=string::npos){t.push_back(string(1,c));++i;continue;}throw runtime_error("invalid token");}t.push_back("<eof>");return t;}
struct AST{string op;unique_ptr<AST> a,b;};
struct Module{string name;map<string,string> symbols;vector<string> ports;map<string,unique_ptr<AST>> assignments;};
struct Parser{vector<string> t;size_t i=0;explicit Parser(string s):t(lex(s)){}bool take(string s){if(t.at(i)==s){++i;return true;}return false;}void need(string s){if(!take(s))throw runtime_error("expected "+s+" got "+t.at(i));}string id(){auto s=t.at(i);if(s.empty()||!(isalpha((unsigned char)s[0])||s[0]=='_')||set<string>{"module","endmodule","input","output","wire","assign"}.count(s))throw runtime_error("expected identifier");++i;return s;}
 unique_ptr<AST> atom(){if(take("~"))return make_unique<AST>(AST{"~",atom(),nullptr});if(take("(")){auto a=expr(0);need(")");return a;}if(t[i]=="1'b0"||t[i]=="1'b1")return make_unique<AST>(AST{t[i++],nullptr,nullptr});return make_unique<AST>(AST{id(),nullptr,nullptr});}
 int prec(string s){return s=="|"?1:s=="^"?2:s=="&"?3:0;}unique_ptr<AST> expr(int p){auto a=atom();while(prec(t[i])>p){auto op=t[i++];auto b=expr(prec(op));a=make_unique<AST>(AST{op,move(a),move(b)});}return a;}
 Module parse(){Module m;need("module");m.name=id();need("(");if(!take(")")){do{m.ports.push_back(id());}while(take(","));need(")");}need(";");while(!take("endmodule")){if(take("assign")){auto n=id();need("=");auto a=expr(0);need(";");if(!m.assignments.emplace(n,move(a)).second)throw runtime_error("multiple drivers");}else{auto k=t.at(i++);if(k!="input"&&k!="output"&&k!="wire")throw runtime_error("expected declaration");do{auto n=id();if(!m.symbols.emplace(n,k).second)throw runtime_error("duplicate declaration");}while(take(","));need(";");}}need("<eof>");return m;}
};
struct Node{string op;int a=-1,b=-1;};
struct Compiler{Module& m;vector<Node> ir;map<tuple<string,int,int>,int> intern;map<string,int> resolved;set<string> visiting;map<string,int> outputs;size_t folds=0,cse=0;explicit Compiler(Module& mod):m(mod){}
 int emit(string op,int a=-1,int b=-1){if((op=="&"||op=="|"||op=="^")&&a>b)swap(a,b);auto k=make_tuple(op,a,b);auto it=intern.find(k);if(it!=intern.end()){++cse;return it->second;}int n=ir.size();ir.push_back({op,a,b});intern[k]=n;return n;}
 bool constant(int a){return a>=0&&(ir[a].op=="1'b0"||ir[a].op=="1'b1");}
 int lower(const AST& x){if(!x.a){if(x.op=="1'b0"||x.op=="1'b1")return emit(x.op);return signal(x.op);}int a=lower(*x.a),b=x.b?lower(*x.b):-1;if(constant(a)&&(b<0||constant(b))){int u=ir[a].op.back()-'0',v=b<0?0:ir[b].op.back()-'0';int z=x.op=="~"?!u:x.op=="&"?u&v:x.op=="|"?u|v:u^v;++folds;return emit(z?"1'b1":"1'b0");}return emit(x.op,a,b);}
 int signal(string n){if(resolved.count(n))return resolved[n];auto s=m.symbols.find(n);if(s==m.symbols.end())throw runtime_error("undeclared "+n);if(!visiting.insert(n).second)throw runtime_error("cycle");int v;if(s->second=="input")v=emit("input:"+n);else{auto it=m.assignments.find(n);if(it==m.assignments.end())throw runtime_error("undriven "+n);v=lower(*it->second);}visiting.erase(n);return resolved[n]=v;}
 void compile(){set<string> ports(m.ports.begin(),m.ports.end());if(ports.size()!=m.ports.size())throw runtime_error("duplicate port");for(auto& p:ports)if(!m.symbols.count(p)||m.symbols.at(p)=="wire")throw runtime_error("invalid port");for(auto& s:m.symbols)if(s.second!="wire"&&!ports.count(s.first))throw runtime_error("missing port");for(auto& a:m.assignments){if(!m.symbols.count(a.first)||m.symbols.at(a.first)=="input")throw runtime_error("invalid driver");signal(a.first);}for(auto& s:m.symbols)if(s.second=="output")outputs[s.first]=signal(s.first);}
 void mark(int i,set<int>& live){if(i<0||!live.insert(i).second)return;mark(ir[i].a,live);mark(ir[i].b,live);}
 set<int> live(){set<int> l;for(auto& o:outputs)mark(o.second,l);return l;}
 string netlist(){auto l=live();ostringstream o;o<<"module "<<m.name<<"(";for(size_t i=0;i<m.ports.size();++i)o<<(i?",":"")<<m.ports[i];o<<");\n";for(auto& s:m.symbols)if(s.second!="wire")o<<s.second<<" "<<s.first<<";\n";for(int i:l){auto n=ir[i];o<<"wire __ir"<<i<<";\nassign __ir"<<i<<" = ";if(n.op.rfind("input:",0)==0)o<<n.op.substr(6);else if(n.a<0)o<<n.op;else if(n.b<0)o<<n.op<<"__ir"<<n.a;else o<<"__ir"<<n.a<<" "<<n.op<<" __ir"<<n.b;o<<";\n";}for(auto& x:outputs)o<<"assign "<<x.first<<" = __ir"<<x.second<<";\n";o<<"endmodule\n";return o.str();}
};
string sampleModule="module demo(a,b,y,z); input a,b; output y,z; wire dead; assign dead = a ^ b; assign y = (a & b) | (1'b0 & 1'b1); assign z = b & a; endmodule";
int test(){auto m=Parser(sampleModule).parse();Compiler c(m);c.compile();if(c.folds!=1||c.cse==0||c.live().size()>=c.ir.size())return 1;auto n=c.netlist();auto m2=Parser(n).parse();Compiler c2(m2);c2.compile();if(c2.outputs.size()!=2)return 2;for(string s:{"module m(y); output y; assign y = missing; endmodule","module m(y); output y; assign y = ~y; endmodule","module m(a); input a; assign a = 1'b0; endmodule","module m(y); output y; assign y = 1'b0; assign y = 1'b1; endmodule"}){try{auto x=Parser(s).parse();Compiler q(x);q.compile();return 3;}catch(const runtime_error&){}}return 0;}
int main(int argc,char**argv){try{string mode=argc>1?argv[1]:"";if(mode=="--test")return test();if(mode=="--benchmark"){auto a=chrono::steady_clock::now();size_t nodes=0,live=0;for(int i=0;i<10000;++i){auto m=Parser(sampleModule).parse();Compiler c(m);c.compile();nodes+=c.ir.size();live+=c.live().size();}cout<<"modules,ir_nodes,live_nodes,elapsed_us\n10000,"<<nodes<<","<<live<<","<<chrono::duration_cast<chrono::microseconds>(chrono::steady_clock::now()-a).count()<<"\n";return 0;}string s=sampleModule;if(mode=="--stdin"){ostringstream o;o<<cin.rdbuf();s=o.str();}auto m=Parser(s).parse();Compiler c(m);c.compile();cout<<c.netlist();return 0;}catch(const exception& e){cerr<<e.what()<<"\n";return 1;}}
