using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Windows.Forms;

static class Program
{
    [STAThread]
    static int Main(string[] args)
    {
        try
        {
            const string version = "v1.0.0";
            string root = Path.Combine(
                Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location),
                "AutoSplatoon-S3-data");
            string appDir = Path.Combine(root, "app-" + version);
            string exePath = Path.Combine(appDir, "AutoSplatoon.exe");
            string marker = Path.Combine(appDir, ".extracted");

            if (!File.Exists(exePath) || !File.Exists(marker))
            {
                if (Directory.Exists(appDir))
                    Directory.Delete(appDir, true);
                Directory.CreateDirectory(appDir);

                string zipPath = Path.Combine(root, "payload.zip");
                using (Stream res = Assembly.GetExecutingAssembly().GetManifestResourceStream("payload.zip"))
                {
                    if (res == null)
                        throw new InvalidOperationException("payload resource missing");
                    using (FileStream fs = File.Create(zipPath))
                    {
                        res.CopyTo(fs);
                    }
                }
                ZipFile.ExtractToDirectory(zipPath, appDir);
                File.WriteAllText(marker, "ok");
                try { File.Delete(zipPath); } catch { }
            }

            string quotedArgs = "";
            for (int i = 0; i < args.Length; i++)
            {
                if (i > 0) quotedArgs += " ";
                quotedArgs += "\"" + args[i].Replace("\"", "\\\"") + "\"";
            }

            ProcessStartInfo psi = new ProcessStartInfo();
            psi.FileName = exePath;
            psi.WorkingDirectory = appDir;
            psi.Arguments = quotedArgs;
            psi.UseShellExecute = false;
            string tmpDir = Path.Combine(root, "tmp");
            Directory.CreateDirectory(tmpDir);
            psi.EnvironmentVariables["TMP"] = tmpDir;
            psi.EnvironmentVariables["TEMP"] = tmpDir;
            Process.Start(psi);
            return 0;
        }
        catch (Exception ex)
        {
            MessageBox.Show("AutoSplatoon-S3 启动失败：\r\n" + ex.Message,
                "AutoSplatoon-S3", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        }
    }
}
