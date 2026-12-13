#include "FileManager.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <limits>
#include <charconv>
#include <locale>
#include <string_view>

namespace {
constexpr std::size_t MAX_BYTES = 16 * 1024 * 1024;
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
// Reject malformed UTF-8, including overlong sequences and surrogate code points.
bool validUtf8(std::string_view s)
{
    for (std::size_t i=0;i<s.size();) {
        unsigned char b=s[i++];
        if (b<128) continue;
        unsigned cp; int n; unsigned minimum;
        if (b>=0xC2 && b<=0xDF) { cp=b&31; n=1; minimum=0x80; }
        else if (b>=0xE0 && b<=0xEF) { cp=b&15; n=2; minimum=0x800; }
        else if (b>=0xF0 && b<=0xF4) { cp=b&7; n=3; minimum=0x10000; }
        else return false;
        if (s.size()-i<static_cast<std::size_t>(n)) return false;
        while(n--) { unsigned char c=s[i++]; if((c&0xC0)!=0x80) return false; cp=(cp<<6)|(c&63); }
        if(cp<minimum || cp>0x10FFFF || (cp>=0xD800 && cp<=0xDFFF)) return false;
    }
    return true;
}
void utf8(std::string& s, unsigned cp)
{
    if(cp<=0x7F) s+=static_cast<char>(cp);
    else if(cp<=0x7FF) { s+=static_cast<char>(0xC0|(cp>>6)); s+=static_cast<char>(0x80|(cp&63)); }
    else if(cp<=0xFFFF) { s+=static_cast<char>(0xE0|(cp>>12)); s+=static_cast<char>(0x80|((cp>>6)&63)); s+=static_cast<char>(0x80|(cp&63)); }
    else { s+=static_cast<char>(0xF0|(cp>>18)); s+=static_cast<char>(0x80|((cp>>12)&63)); s+=static_cast<char>(0x80|((cp>>6)&63)); s+=static_cast<char>(0x80|(cp&63)); }
}
void quoted(std::ostream& out, const std::string& s)
{
    require(validUtf8(s), "Text is not valid UTF-8; use UTF-8 input");
    const char* hex="0123456789abcdef";
    out << '"';
    for(unsigned char c:s) {
        if(c=='"' || c=='\\') out << '\\' << static_cast<char>(c);
        else if(c<32) out << "\\u00" << hex[c>>4] << hex[c&15];
        else out << static_cast<char>(c);
    }
    out << '"';
}
// Small schema-specific JSON reader. Field order matches the writer; no generic DOM.
class Reader {
    const std::string& text;
    std::size_t pos=0;
    void ws() { while(pos<text.size() && (text[pos]==' '||text[pos]=='\t'||text[pos]=='\r'||text[pos]=='\n')) ++pos; }
    char get() { require(pos<text.size(),"Unexpected end of JSON"); return text[pos++]; }
    unsigned hex4() {
        unsigned cp=0;
        for(int i=0;i<4;++i) { char c=get(); unsigned d;
            if(c>='0'&&c<='9') d=c-'0'; else if(c>='a'&&c<='f') d=c-'a'+10;
            else if(c>='A'&&c<='F') d=c-'A'+10; else throw std::runtime_error("Invalid Unicode escape");
            cp=cp*16+d;
        } return cp;
    }
public:
    explicit Reader(const std::string& s):text(s) { require(validUtf8(s),"Invalid UTF-8 JSON"); }
    bool take(char c) { ws(); if(pos<text.size()&&text[pos]==c){++pos;return true;}return false; }
    void expect(char c) { require(take(c),"Unexpected JSON punctuation"); }
    std::string string() {
        expect('"'); std::string result;
        for(;;) { unsigned char c=get(); if(c=='"') return result;
            require(c>=32,"Unescaped control character");
            if(c!='\\'){result+=static_cast<char>(c);continue;}
            switch(get()) {
            case '"': result+='"';break; case '\\': result+='\\';break; case '/': result+='/';break;
            case 'b': result+='\b';break; case 'f':result+='\f';break; case 'n':result+='\n';break;
            case 'r':result+='\r';break; case 't':result+='\t';break;
            case 'u': { unsigned cp=hex4();
                if(cp>=0xD800&&cp<=0xDBFF){require(get()=='\\'&&get()=='u',"Missing low surrogate");unsigned lo=hex4();require(lo>=0xDC00&&lo<=0xDFFF,"Invalid low surrogate");cp=0x10000+((cp-0xD800)<<10)+(lo-0xDC00);}
                else require(cp<0xDC00||cp>0xDFFF,"Unexpected low surrogate");
                utf8(result,cp); break; }
            default: throw std::runtime_error("Invalid JSON escape");
            }
        }
    }
    void key(const char* name, bool first=false) { if(!first) expect(','); require(string()==name,"Unexpected JSON field or field order"); expect(':'); }
    long long number() {
        ws(); auto begin=pos;
        if(pos<text.size()&&text[pos]=='-') ++pos;
        auto digits=pos;
        while(pos<text.size()&&text[pos]>='0'&&text[pos]<='9') ++pos;
        require(pos>digits && (pos-digits==1||text[digits]!='0'),"Invalid integer");
        long long value=0; auto r=std::from_chars(text.data()+begin,text.data()+pos,value);
        require(r.ec==std::errc{},"Integer out of range"); return value;
    }
    int integer() { auto n=number(); require(n>=0&&n<=std::numeric_limits<int>::max(),"Invalid nonnegative integer");return static_cast<int>(n); }
    bool boolean() { ws(); if(text.compare(pos,4,"true")==0){pos+=4;return true;} if(text.compare(pos,5,"false")==0){pos+=5;return false;}throw std::runtime_error("Expected boolean"); }
    template<class F> void array(F f) { expect('[');if(take(']'))return;do{f();}while(take(','));expect(']'); }
    void end() { ws(); require(pos==text.size(),"Trailing content in JSON"); }
};

std::string serialize(const AppState& s)
{
    std::ostringstream o; o.imbue(std::locale::classic());
    o << "{\n  \"version\": 2,\n  \"nextId\": " << s.tasks.nextTaskId() << ",\n  \"categories\": [";
    for(int i=0;i<s.categories.size();++i){if(i)o<<", ";quoted(o,s.categories.getCategory(i));}
    o << "],\n  \"tasks\": [";
    bool first=true;
    s.tasks.forEach([&](const Task& t){
        if(!first) o<<',';
        first=false; o<<"\n    {\"id\": "<<t.getId()<<", \"title\": "; quoted(o,t.getTitle());
        o<<", \"description\": ";quoted(o,t.getDescription()); o<<", \"category\": ";quoted(o,t.getCategory());
        o<<", \"priority\": "<<static_cast<int>(t.getPriority())<<", \"status\": "<<static_cast<int>(t.getStatus());
        o<<", \"creationDate\": ";quoted(o,t.getCreationDate()); o<<", \"dueDate\": ";quoted(o,t.getScheduledDate());
        o<<", \"dueTime\": ";quoted(o,t.getDueTime()); o<<", \"recurringSourceId\": "<<t.getRecurringSourceId(); o<<", \"completionDate\": "; quoted(o,t.getCompletionDate()); o<<'}';
    });
    o<<"\n  ],\n  \"navigationId\": "<<s.navigation.currentId()<<",\n  \"pending\": [";
    first=true;s.pending.forEach([&](int id){if(!first)o<<", ";first=false;o<<id;});
    o<<"],\n  \"recurring\": [";first=true;
    s.recurring.forEach([&](const CircularLinkedList::Schedule& r){if(!first)o<<',';first=false;o<<"\n    {\"taskId\": "<<r.taskId<<", \"lastGeneratedDate\": ";quoted(o,r.lastGeneratedDate);o<<", \"paused\": "<<(r.paused?"true":"false")<<'}';});
    o<<"\n  ],\n  \"reminders\": [";first=true;
    s.reminders.entries().forEach([&](const Reminder& r){if(!first)o<<',';first=false;o<<"\n    {\"taskId\": "<<r.taskId<<", \"dueAt\": "<<r.dueAt<<", \"repeatMinutes\": "<<r.repeatMinutes<<'}';});
    o<<"\n  ],\n  \"dependencies\": [";first=true;
    s.dependencies.forEachEdge([&](int p,int d){if(!first)o<<',';first=false;o<<"\n    {\"prerequisite\": "<<p<<", \"dependent\": "<<d<<'}';});
    o<<"\n  ]\n}\n";
    return o.str();
}

void deserialize(const std::string& data, AppState& s)
{
    Reader r(data);r.expect('{');r.key("version",true);const auto version=r.number();require(version==1||version==2,"Unsupported JSON version");
    r.key("nextId");const auto nextId=r.number();
    r.key("categories");while(s.categories.size()>1)s.categories.removeCategory(1);
    int categories=0;
    r.array([&]{ auto c=r.string();if(categories++==0) require(c=="General","General must be first category");else require(s.categories.addCategory(c)&&s.categories.getCategory(s.categories.size()-1)==c,"Invalid or duplicate category"); });
    require(categories>0,"Missing General category");
    r.key("tasks");r.array([&]{
        r.expect('{');r.key("id",true);int id=r.integer();r.key("title");auto title=r.string();
        r.key("description");auto desc=r.string();r.key("category");auto category=r.string();
        r.key("priority");int p=r.integer();r.key("status");int status=r.integer();
        r.key("creationDate");auto created=r.string();r.key("dueDate");auto due=r.string();
        r.key("dueTime");auto time=r.string();r.key("recurringSourceId");int source=r.integer();
        std::string completed; if(version==2){r.key("completionDate");completed=r.string();} r.expect('}');
        require(id>0 && title.find_first_not_of(" \t")!=std::string::npos && p<=3 && status<=2 && source<id &&
            isValidDate(created)&&isValidDate(due)&&isValidTime(time)&&s.categories.findCategory(category)>=0 &&
            s.categories.getCategory(s.categories.findCategory(category))==category,"Invalid task fields");
        Task task(id,title,desc,category,static_cast<Priority>(p),due,source,time,created,static_cast<TaskStatus>(status),completed);
        require(s.tasks.appendRestored(task)&&s.navigation.append(id)&&s.dependencies.addVertex(id),"Duplicate or out-of-order task ID");
    });
    require(s.tasks.restoreNextId(nextId),"Invalid next task ID");
    r.key("navigationId");int nav=r.integer();require(s.tasks.isEmpty()?nav==0:s.navigation.select(nav),"Invalid navigation selection");
    r.key("pending");r.array([&]{int id=r.integer();const Task* t=s.tasks.find(id);require(t&&t->getStatus()==TaskStatus::Pending&&!s.pending.contains(id)&&s.pending.enqueue(id),"Invalid or duplicate pending ID");});
    s.tasks.forEach([&](const Task& t){require(t.getStatus()!=TaskStatus::Pending||s.pending.contains(t.getId()),"Missing pending task ID");});
    r.key("recurring");r.array([&]{r.expect('{');r.key("taskId",true);int id=r.integer();r.key("lastGeneratedDate");auto date=r.string();r.key("paused");bool paused=r.boolean();r.expect('}');require(s.recurring.enable(id,s.tasks,date)&&s.recurring.setPaused(id,paused),"Invalid recurring schedule");});
    r.key("reminders");r.array([&]{r.expect('{');r.key("taskId",true);int id=r.integer();r.key("dueAt");auto due=r.number();r.key("repeatMinutes");int repeat=r.integer();r.expect('}');require(s.reminders.restore({id,due,repeat},s.tasks),"Invalid or duplicate reminder");});
    r.key("dependencies");r.array([&]{r.expect('{');r.key("prerequisite",true);int p=r.integer();r.key("dependent");int d=r.integer();r.expect('}');require(s.addDependency(d,p)==Graph::Result::Added,"Invalid, duplicate or cyclic dependency");});
    r.expect('}');r.end();
    // The original list order is retained; derived indexes are reconstructed.
    // Preserve a balanced index on load to avoid a deep right-skewed tree.
    s.tasks.rebalanceTree();
}
}

bool FileManager::save(const std::filesystem::path& path,const AppState& state,std::string& error)
{
    error.clear(); auto temp=path;temp+=".tmp";
    try {
        const auto data=serialize(state);require(data.size()<=MAX_BYTES,"JSON file exceeds 16 MiB limit");
        // Write in the same directory, then replace the target only after successful close.
        std::ofstream out(temp,std::ios::binary|std::ios::trunc);require(static_cast<bool>(out),"Cannot open temporary save file");
        out.write(data.data(),static_cast<std::streamsize>(data.size()));out.close();require(static_cast<bool>(out),"Could not finish writing JSON");
        std::filesystem::rename(temp,path);return true;
    } catch(const std::exception& e) {error=e.what();std::error_code ignored;std::filesystem::remove(temp,ignored);return false;}
}
FileManager::LoadResult FileManager::load(const std::filesystem::path& path,AppState& state,std::string& error)
{
    error.clear();try {
        if(!std::filesystem::exists(path))return LoadResult::Missing;
        require(std::filesystem::is_regular_file(path),"Save path is not a regular file");
        auto size=std::filesystem::file_size(path);require(size<=MAX_BYTES,"JSON file exceeds 16 MiB limit");
        std::ifstream in(path,std::ios::binary);require(static_cast<bool>(in),"Cannot open JSON file");
        std::string data(static_cast<std::size_t>(size),'\0');in.read(data.data(),static_cast<std::streamsize>(data.size()));
        require(static_cast<bool>(in)&&in.peek()==std::char_traits<char>::eof()&&!in.bad(),"Could not read complete JSON file");
        AppState candidate;deserialize(data,candidate);state.swap(candidate);return LoadResult::Loaded;
    }catch(const std::exception& e){error=e.what();return LoadResult::Failed;}
}
