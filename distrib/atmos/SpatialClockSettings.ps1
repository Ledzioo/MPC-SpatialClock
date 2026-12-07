# Opens the MPC SpatialClock settings page without a player (for MPC-HC, where the page cannot be opened).
# The renderer must be installed (Installer.bat). Changes are saved to the same registry key the player uses.
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

[StructLayout(LayoutKind.Sequential)]
public struct CAUUID { public uint cElems; public IntPtr pElems; }

[ComImport, Guid("B196B28B-BAB4-101A-B69C-00AA00341D07"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface ISpecifyPropertyPages
{
    [PreserveSig] int GetPages(out CAUUID pPages);
}

public static class SpatialClockSettings
{
    [DllImport("oleaut32.dll")]
    static extern int OleCreatePropertyFrame(IntPtr hwndOwner, int x, int y,
        [MarshalAs(UnmanagedType.LPWStr)] string caption, int cObjects, ref IntPtr ppUnk,
        int cPages, IntPtr pPageClsID, int lcid, int reserved, IntPtr pvReserved);

    public static int Show(string clsid)
    {
        object filter = Activator.CreateInstance(Type.GetTypeFromCLSID(new Guid(clsid), true));
        IntPtr unk = Marshal.GetIUnknownForObject(filter);
        try {
            ISpecifyPropertyPages spp = (ISpecifyPropertyPages)filter;
            CAUUID pages;
            int hr = spp.GetPages(out pages);
            if (hr < 0) { return hr; }
            hr = OleCreatePropertyFrame(IntPtr.Zero, 0, 0, "MPC SpatialClock", 1, ref unk,
                (int)pages.cElems, pages.pElems, 0, 0, IntPtr.Zero);
            Marshal.FreeCoTaskMem(pages.pElems);
            return hr;
        } finally {
            Marshal.Release(unk);
            Marshal.ReleaseComObject(filter);
        }
    }
}
"@

try {
    $hr = [SpatialClockSettings]::Show('601D2A2B-9CDE-40bd-8650-0485E3522727')
    if ($hr -lt 0) {
        Write-Host ('Could not open the settings page (HRESULT 0x{0:X8}).' -f $hr)
        exit 1
    }
} catch {
    Write-Host 'Could not open the settings page. Is the renderer installed (Installer.bat)?'
    Write-Host $_.Exception.Message
    exit 1
}
