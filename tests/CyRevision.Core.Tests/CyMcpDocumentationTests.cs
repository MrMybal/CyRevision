using System.Text.Json.Nodes;
using CyRevision.Automation;

namespace CyRevision.Core.Tests;

public sealed class CyMcpDocumentationTests
{
    [Fact]
    public void IndexDoesNotReadBodiesAndEncodesTheLocalReaderLink()
    {
        string directory=Path.Combine(Path.GetTempPath(),"CyRevision docs "+Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(directory);
        try{
            string path=Path.Combine(directory,"AutomationAI.md");
            using var locked=new FileStream(path,FileMode.CreateNew,FileAccess.ReadWrite,FileShare.None);
            var entries=CyMcpDocumentation.DefaultEntries(directory).OfType<JsonObject>().ToArray();
            var guide=Assert.Single(entries.Where(entry=>entry["id"]!.GetValue<string>()=="ai-guide"));
            Assert.Equal("cyrevision://documentation/ai-guide",guide["uri"]!.GetValue<string>());
            Assert.Equal(path,guide["resourcePath"]!.GetValue<string>());
            Assert.False(guide.ContainsKey("text"));
            var manual=Assert.Single(entries.Where(entry=>entry["id"]!.GetValue<string>()=="manual-fr"));
            Assert.Equal("cydoc",manual["format"]!.GetValue<string>());
            Assert.Contains("%20",manual["uri"]!.GetValue<string>());
            Assert.EndsWith("#/fr/code-and-ai",manual["uri"]!.GetValue<string>());
            Assert.False(manual.ContainsKey("resourcePath"));
        }finally{Directory.Delete(directory,true);}
    }
}
