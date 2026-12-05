using System.Text.Json.Nodes;

namespace CyRevision.Automation;

/// <summary>Host-selected documentation metadata. Bodies are read by native resources on demand.</summary>
public static class CyMcpDocumentation
{
    public static JsonArray DefaultEntries(string? directory=null)
    {
        string root=Path.GetFullPath(directory??Path.Combine(AppContext.BaseDirectory,"Documentation"));
        var entries=new JsonArray();
        void Resource(string id,string title,string file,string format,string mime,string kind="app",string language="en"){
            string path=Path.Combine(root,file);
            if(File.Exists(path))entries.Add(new JsonObject{["id"]=id,["title"]=title,["uri"]="cyrevision://documentation/"+id,["kind"]=kind,["format"]=format,["mimeType"]=mime,["resourcePath"]=path,["language"]=language});
        }
        Resource("ai-guide","CyRevision AI automation guide","AutomationAI.md","markdown","text/markdown","ai");
        Resource("documentation-guide","CyRevision documentation integration guide","DocAI.md","markdown","text/markdown","ai");
        foreach(string language in new[]{"en","fr"})
            entries.Add(new JsonObject{["id"]="manual-"+language,["title"]="CyRevision manual ("+language+")",["uri"]=new Uri(Path.Combine(root,"Documentation.html")).AbsoluteUri+"#/"+language+"/code-and-ai",["kind"]="app",["format"]="cydoc",["mimeType"]="text/html",["language"]=language});
        // Text exports complement the CyDoc reader; the index never parses bundles.
        Resource("manual-text-en","CyRevision full manual text (English)","Manual.en.md","markdown","text/markdown");
        Resource("manual-text-fr","CyRevision full manual text (français)","Manual.fr.md","markdown","text/markdown",language:"fr");
        return entries;
    }
}
