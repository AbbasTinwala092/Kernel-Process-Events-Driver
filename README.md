🛡️ Kernel Process & Thread Monitoring Driver

This project is a simple Windows Kernel-Mode monitoring system that logs process creation, process termination, thread creation, and thread termination events.

It is a great learning reference for:
✅ Windows kernel development
✅ IRP and IOCTL communication
✅ Process & thread monitoring callbacks
✅ User-kernel communication


📌 Project Structure

This repository contains two components:

Component	Description
Driver (.sys)	Runs in the Windows kernel. Registers callback routines to capture process & thread events and stores them in an internal event queue.
UserLogger (.exe)	User-mode application that communicates with the driver through IOCTL calls and logs events to a text file.


🔍 Process Monitoring API Support

The driver supports two different process notification APIs:

API	Notes
PsSetCreateProcessNotifyRoutine	Legacy version – only provides PID and flags. Limited event context.
PsSetCreateProcessNotifyRoutineEx ✅ (Enabled)	Extended version – provides process image path, parent PID, command-line (when available), and more detailed creation info.

Both implementations exist in the driver source — the legacy routine is commented out.
You can switch API usage by modifying the code depending on your requirements.


🧩 What Data is Captured?

For each event, the driver collects:

Event Type	Captured Details
Process Create	PID, Parent PID, Image Path, Command-Line (best-effort), Creator Thread Info
Process Exit	PID
Thread Create	TID, Parent PID
Thread Exit	TID, Parent PID

Events are queued in kernel memory and sent to user-mode when requested via IOCTL.


⚙️ Build Requirements

You will need:

✅ Visual Studio (2019 or later recommended)
✅ Windows Driver Kit (WDK) installed
✅ Project set as Kernel Mode Driver (KMDF)
✅ Build as x64 Debug or Release


🏁 Running the Driver

Because this is an unsigned test driver, Windows must be placed into Test Mode:

bcdedit /set testsigning on
shutdown /r /t 0

After reboot:

1️⃣ Load the driver:
Using sc.exe or OSR Loader
Ensure admin rights

2️⃣ Run the UserLogger application:
The console + log file will show all captured events

📄 Debugging Option

If you do not want to compile the UserLogger, you can still verify driver behavior by monitoring kernel prints with:
📌 DbgView / WinDbg (DebugView recommended)


✨ Features

✅ Kernel-level monitoring
✅ IOCTL communication
✅ Thread + process lifecycle logging
✅ Works without ETW or heavyweight drivers
✅ Great learning reference for EDR-style telemetry
