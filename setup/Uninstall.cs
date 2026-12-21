using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

internal static class PresenceUninstaller
{
    const string UpgradeCode = "{9B75DF26-87ED-4C4F-BD57-39F4DE5D2F32}";
    const uint NoMoreItems = 259;

    [DllImport("msi.dll", CharSet = CharSet.Unicode)]
    static extern uint MsiEnumRelatedProducts(string upgradeCode, uint reserved, uint index, StringBuilder productCode);

    static string ProductCode()
    {
        var product = new StringBuilder(39);
        uint result = MsiEnumRelatedProducts(UpgradeCode, 0, 0, product);
        if (result == NoMoreItems) return null;
        Guid code;
        if (result != 0 || !Guid.TryParse(product.ToString(), out code))
            throw new InvalidOperationException("Windows Installer could not identify the installation.");
        return code.ToString("B").ToUpperInvariant();
    }

    [STAThread]
    static int Main(string[] args)
    {
        bool quiet = Array.Exists(args, a => a == "--quiet");
        bool french = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "fr";
        try {
            string product = ProductCode();
            if (Array.Exists(args, a => a == "--self-test")) return 0;
            if (product == null) {
                if (!quiet) MessageBox.Show(french ? "Discord Presence est déjà désinstallé." : "Discord Presence is already uninstalled.", "Discord Presence");
                return 0;
            }
            // Windows Installer owns the installed files and invokes the shared cleanup action.
            // Release the installed executable immediately so MSI can remove it.
            var start = new ProcessStartInfo(Path.Combine(Environment.SystemDirectory, "msiexec.exe"),
                "/x " + product + (quiet ? " /qn /norestart" : " /norestart")) { UseShellExecute = false };
            using (var installer = Process.Start(start)) {
                if (installer == null) throw new InvalidOperationException("Windows Installer did not start.");
                if (quiet && !String.Equals(Path.GetDirectoryName(Application.ExecutablePath),
                    Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DiscordPresence"), StringComparison.OrdinalIgnoreCase)) {
                    installer.WaitForExit();
                    return installer.ExitCode;
                }
            }
            return 0;
        } catch (Exception ex) {
            if (!quiet) MessageBox.Show(ex.Message, "Discord Presence", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        }
    }
}
