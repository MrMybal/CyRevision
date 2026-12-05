#include <cymcp/core.hpp>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>

using namespace cymcp;
extern "C" {
void* cyrevision_cymcp_create(const char*,const char*,void*,const char*(*)(void*,const char*,const char*,const char*,const CallContext*,int),void(*)(const char*),void(*)(void*,const char*));
char* cyrevision_cymcp_request(void*,const char*);
void cyrevision_cymcp_free(char*);
void cyrevision_cymcp_destroy(void*);
int cyrevision_cymcp_features();
void* cyrevision_cymcp_trace_start(const char*);
void cyrevision_cymcp_trace_stop(void*);
}
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
struct Host {std::atomic<int> calls{0},writes{0};std::atomic<bool> allowed{true},readable{true};};
const char* host(void* opaque,const char* name,const char* arguments,const char*,const CallContext* context,int phase){
    auto& state=*static_cast<Host*>(opaque);Json result;
    if(phase==0)result={{"allowed",std::string(name)=="resources.read"?state.readable.load():state.allowed.load()}};
    else {
        context->cancellation.check();++state.calls;const auto args=Json::parse(arguments);
        if(std::string(name)=="project.write"){
            ++state.writes;result={{"lines",{"begin","ERROR one","context","error two","end"}}};
        }else result={{"id",args.value("id",0)},{"value",17}};
    }
    const auto text=Json{{"ok",true},{"result",result}}.dump();auto* bytes=static_cast<char*>(std::malloc(text.size()+1));std::memcpy(bytes,text.c_str(),text.size()+1);return bytes;
}
void release(const char* p){std::free(const_cast<char*>(p));}
struct Runtime {
    Host state;void* handle=nullptr;
    Runtime(bool code,const std::filesystem::path& document){
        Json catalogue=Json::array();
        for(const auto& name:{"project.read","project.write","git.state","files.list"})
            catalogue.push_back({{"name",name},{"description","Read searchable application metadata"},{"inputSchema",{{"type","object"},{"properties",{{"id",{{"type","integer"}}}}},{"additionalProperties",false}}},{"outputSchema",{{"type","object"}}},{"readOnly",std::string(name)!="project.write"}});
        for(int i=0;i<42;++i)catalogue.push_back({{"name","extra.op"+std::to_string(i)},{"description","Find special searchable detail"},{"inputSchema",{{"type","object"}}},{"outputSchema",{{"type","object"}}},{"readOnly",true}});
        Json options={{"accessProfile","protected_access"},{"codeMode",code},{"pageSize",2},{"chunkBytes",128},{"documentation",{
            {{"id","ai"},{"title","Private guide title"},{"uri","cyrevision://documentation/ai"},{"kind","ai"},{"format","markdown"},{"mimeType","text/markdown"},{"resourcePath",path_utf8(document)}},
            {{"id","manual"},{"title","Full CyDoc"},{"uri","https://example.invalid/manual#/fr/start"},{"format","cydoc"}},
            {{"id","pdf"},{"title","PDF reference"},{"uri","https://example.invalid/manual.pdf"},{"format","pdf"}}
        }}};
        handle=cyrevision_cymcp_create(catalogue.dump().c_str(),options.dump().c_str(),&state,host,release,nullptr);check(handle,"create bridge runtime");
    }
    ~Runtime(){if(handle)cyrevision_cymcp_destroy(handle);}
    Json request(Json request){auto* p=cyrevision_cymcp_request(handle,request.dump().c_str());check(p,"allocated response");auto value=Json::parse(p);cyrevision_cymcp_free(p);return value;}
    Json tool(std::string name,Json args=Json::object()){auto value=request({{"command","tool"},{"name",name},{"arguments",args}});if(!value.at("ok"))throw std::runtime_error(value.dump());return value.at("result");}
    void error(std::string name,Json args){check(!request({{"command","tool"},{"name",name},{"arguments",args}}).at("ok").get<bool>(),"expected denied/invalid call");}
};
void run(bool code,const std::filesystem::path& document){
    {std::ofstream file(document);file<<"BEFORE\n";}
    Runtime runtime(code,document);
    auto bootstrap=runtime.request({{"command","mcp"},{"request",{{"jsonrpc","2.0"},{"id",1},{"method","tools/list"}}}}).dump();
    check(bootstrap.find("Private guide title")==std::string::npos,"bootstrap contains no documentation metadata");
    check(bootstrap.find("project.read")==std::string::npos,"bootstrap contains no business schemas");
    auto groups=runtime.tool("cy_tools_search",{{"view","categories"}});check(groups.at("total_functions")==48,"all operations counted");check(groups.at("total_categories")==5,"category totals");
    auto categoryPage=runtime.tool("cy_tools_search",{{"view","categories"},{"cursor",groups.at("nextCursor")}});check(!categoryPage.at("categories").empty(),"categories paginated");
    auto selected=runtime.tool("cy_tools_search",{{"category","project"},{"query","metadata"}});check(selected.at("tools").size()==2,"exact category and description search");
    check(runtime.tool("cy_tools_describe",{{"name","project.read"}}).dump().find("inputSchema")!=std::string::npos,"schema loaded on demand");
    auto result=runtime.tool("cy_tools_call",{{"name","project.read"},{"arguments",{{"id",23}}}});check(result.dump().find("23")!=std::string::npos,"simple application call");
    runtime.state.allowed=false;runtime.error("cy_tools_call",{{"name","project.write"}});runtime.state.allowed=true;check(runtime.state.writes==0,"policy denied before execution");
    runtime.error("cy_tools_call",{{"name","project.write"},{"arguments",{{"id","wrong"}}}});check(runtime.state.writes==0,"original schema enforced");
    runtime.error("cy_tools_call",{{"name","project.write"},{"grep",{{"text","error"},{"limit",0}}}});check(runtime.state.writes==0,"grep validated before mutation");
    auto page=runtime.tool("cy_tools_call",{{"name","project.write"},{"grep",{{"text","error"},{"ignore_case",true},{"limit",1},{"context_lines",1}}}});
    check(page.at("matches").size()==1,"grep first page");check(page.at("matches")[0].contains("before")&&page.at("matches")[0].contains("after"),"grep context");
    const auto uri=page.at("resource").at("uri");int matches=1;
    while(!page.at("complete").get<bool>()){
        page=runtime.tool("cy_resources_grep",{{"uri",uri},{"text","error"},{"ignore_case",true},{"limit",1},{"context_lines",1},{"cursor",page.at("nextCursor")}});matches+=static_cast<int>(page.at("matches").size());
    }
    check(matches==2&&runtime.state.writes==1,"pagination never replays mutation");
    runtime.state.readable=false;runtime.error("cy_resources_read",{{"uri",uri}});runtime.state.readable=true;
    auto docs=runtime.tool("cy_tools_search",{{"view","documentation"},{"kind","ai"}});check(docs.at("documentation")[0].at("readable")==true,"registered document readable");
    auto manual=runtime.tool("cy_tools_search",{{"view","documentation"},{"query","cydoc"}});check(manual.at("documentation")[0].at("readable")==false,"external CyDoc link not fetched");
    auto docsPage=runtime.tool("cy_tools_search",{{"view","documentation"}});check(docsPage.contains("nextCursor"),"documentation pagination");
    check(runtime.tool("cy_tools_search",{{"view","documentation"},{"cursor",docsPage.at("nextCursor")}}).at("documentation").size()==1,"documentation next page");
    {std::ofstream file(document);file<<"AFTER!\n";}
    check(runtime.tool("cy_resources_read",{{"uri","cyrevision://documentation/ai"}}).dump().find("AFTER!")!=std::string::npos,"document first opened on demand");
    {std::ofstream file(document);file<<"CHANGE\n";}
    check(runtime.tool("cy_resources_read",{{"uri","cyrevision://documentation/ai"}}).dump().find("AFTER!")!=std::string::npos,"document reads immutable snapshot");
    if(code){
        auto chain=runtime.tool("cy_tools_execute",{{"code","const a=await tools.call('project.read',{id:input.id}); const b=await tools.call('project.read',{id:a.value}); return {id:b.id};"},{"input",{{"id",3}}}});
        check(chain.at("calls")==2&&chain.at("result").at("id")==17,"embedded chain returns selected result");
        runtime.state.allowed=false;runtime.error("cy_tools_execute",{{"code","await tools.call('project.write',{}); return 1;"}});runtime.state.allowed=true;
        check(runtime.state.writes==1,"Code Mode respects original policy");
        runtime.tool("cy_tools_execute",{{"code","const r=await tools.call('project.write',{}, {grep:{text:'error',ignore_case:true,limit:1,context_lines:1}}); return r.matches;"}});check(runtime.state.writes==2,"native grep in VM invokes once");
        runtime.error("cy_tools_execute",{{"code","await tools.call('project.write',{}); throw new Error('stop');"}});check(runtime.state.writes==3,"failed VM never retries completed write");
        check(runtime.tool("cy_tools_execute",{{"code","return [typeof require, typeof process, typeof fetch];"}}).at("result")==Json({"undefined","undefined","undefined"}),"no Node/shell/network globals");
    }else runtime.error("cy_tools_execute",{{"code","return 1;"}});
    runtime.request({{"command","cancel"}});runtime.error("cy_tools_call",{{"name","project.read"}});runtime.request({{"command","reset-cancellation"}});
    check(runtime.tool("cy_tools_call",{{"name","project.read"}}).contains("value"),"cancellation reset");
}
}
int main(){
    const auto directory=std::filesystem::temp_directory_path()/std::filesystem::u8path("cyrevision-sdk-test-"+random_token(16));std::filesystem::create_directories(directory);void* trace=nullptr;
    try{
        if(cyrevision_cymcp_features()&2){trace=cyrevision_cymcp_trace_start(path_utf8(directory/"application.cytrace").c_str());check(trace,"application trace starts");}
        run(false,directory/"guide.md");if(cyrevision_cymcp_features()&1)run(true,directory/"guide.md");
        if(trace){cyrevision_cymcp_trace_stop(trace);trace=nullptr;check(std::filesystem::file_size(directory/"application.cytrace")>0,"application trace finalized");}
        std::filesystem::remove_all(directory);std::cout<<"CyRevision gateway integration passed\n";return 0;
    }catch(const std::exception& error){if(trace)cyrevision_cymcp_trace_stop(trace);std::filesystem::remove_all(directory);std::cerr<<error.what()<<'\n';return 1;}
}
