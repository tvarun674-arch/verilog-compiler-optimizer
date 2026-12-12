#include <memory>
#include <string>
struct Node{char op;int value;std::unique_ptr<Node> left,right;int eval()const{if(op=='c')return value;int a=left->eval(),b=right->eval();return op=='&'?(a&b):op=='|'?(a|b):(a^b);}void fold(){if(op=='c')return;left->fold();right->fold();value=eval();op='c';left.reset();right.reset();}};
int main(){Node n{'&',0,std::make_unique<Node>(Node{'c',1,{},{}}),std::make_unique<Node>(Node{'c',0,{},{}})};n.fold();return n.op!='c'||n.value!=0||n.left!=nullptr;}