Windows 98 SE
=============

ES1969.sys from `src/win2k` also runs on Windows 98 SE as a WDM driver
(NTKERN, PortCls). Three things differ from Windows 2000 and later; they are
built in with `ES1969_WIN98`:

- **PCI configuration space.** NTKERN's PDOs for PCI.VXD devices do not carry
  out `IRP_MN_READ_CONFIG`/`IRP_MN_WRITE_CONFIG`, so DDMA stayed off and
  playback never started. `cfg98.cpp` reaches the configuration space of the
  first Solo-1 on the bus through ports CF8h/CFCh and turns its bus mastering
  on.
- **Interrupt.** Windows 98 SE's PortCls connects the `IInterruptSync` object,
  but never runs the service routines registered with it. `irq98.cpp`
  connects the adapter's ISR with `IoConnectInterrupt` as well.
- **Image layout.** NTKERN maps the file as it is on disk. The driver is
  linked like Windows 98's own WDM drivers (`/BASE:0x10000 /ALIGN:16
  /FILEALIGN:16`), otherwise it faults with exception 0E on load.

`es1969.inf` is the Windows 2000 INF made into a Windows 98 INF:
undecorated sections, `DevLoader=*ntkern` through `WDMAUDIO.Registration`,
no NT services, no catalog and no gameport child (Windows 98 cannot translate
the resources of the WDM child, Code 33).

Building
--------

On Linux with [msvc-wine](https://github.com/mstorsjo/msvc-wine), the headers
of the NuGet WDK and `llvm-dlltool`:

    MSVC=/opt/msvc WDK=/path/to/wdk/c/Include/10.0.26100.0 src/win98/build.sh [OUT]

The x86 WDK no longer ships kernel libraries. The import libraries for
NTKERN (`ntoskrnl.def`, `hal.def`) and `portcls.def` are made with
`llvm-dlltool`, and `stdunk.cpp` replaces `stdunk.lib`. The output directory
(default `src/win98/build`) gets `es1969.sys` and `es1969.inf`.

Installing
----------

Copy `es1969.sys` and `es1969.inf` to a directory, then in Device Manager
update the driver of the PCI Multimedia Audio Device and point it there.
