//#include <ntddk.h> 
//#define DEVICE_NAME L"\\Device\\ProcMonDevice" 
//#define SYMLINK_NAME L"\\DosDevices\\ProcMonLink" 
//#define IOCTL_GET_PROCINFO CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS) 
//
//typedef enum _MON_EVENT_TYPE
//{
//    EVENT_TYPE_PROCESS,
//    EVENT_TYPE_THREAD
//} MON_EVENT_TYPE;
//
//typedef struct _EVENT_INFO
//{
//    MON_EVENT_TYPE Type;
//    ULONG ProcessId;
//    ULONG ParentId; // For threads, this is the owning process ID 
//    ULONG ThreadId; // For process events, this will be 0 
//    BOOLEAN IsCreate;
//    WCHAR ImageName[260]; // Optional, if you want process image name 
//} EVENT_INFO, * PEVENT_INFO;
//
//#define MAX_EVENT_QUEUE 256 
//EVENT_INFO g_EventQueue[MAX_EVENT_QUEUE];
//ULONG g_EventCount = 0;
//FAST_MUTEX g_QueueLock;
//PDEVICE_OBJECT g_DeviceObject = NULL;
//
//VOID ProcessNotifyRoutine(HANDLE ParentId, HANDLE ProcessId, BOOLEAN Create)
//{
//    ExAcquireFastMutex(&g_QueueLock);
//    if (g_EventCount < MAX_EVENT_QUEUE)
//    {
//        g_EventQueue[g_EventCount].Type = EVENT_TYPE_PROCESS;
//        g_EventQueue[g_EventCount].ProcessId = (ULONG)(ULONG_PTR)ProcessId;
//        g_EventQueue[g_EventCount].ParentId = (ULONG)(ULONG_PTR)ParentId;
//        g_EventQueue[g_EventCount].ThreadId = 0;
//        g_EventQueue[g_EventCount].IsCreate = Create;
//        RtlZeroMemory(g_EventQueue[g_EventCount].ImageName, sizeof(WCHAR) * 260);
//        g_EventCount++;
//    }
//    ExReleaseFastMutex(&g_QueueLock);
//    if (Create)
//    {
//        DbgPrint(">>> Process created: %u (Parent %u)\n", (ULONG)(ULONG_PTR)ProcessId, (ULONG)(ULONG_PTR)ParentId);
//    }
//    else {
//        DbgPrint(">>> Process terminated: %u (Parent %u)\n", (ULONG)(ULONG_PTR)ProcessId, (ULONG)(ULONG_PTR)ParentId);
//    }
//}
//
//VOID ThreadNotifyRoutine(HANDLE ProcessId, HANDLE ThreadId, BOOLEAN Create)
//{
//    ExAcquireFastMutex(&g_QueueLock);
//    if (g_EventCount < MAX_EVENT_QUEUE)
//    {
//        g_EventQueue[g_EventCount].Type = EVENT_TYPE_THREAD;
//        g_EventQueue[g_EventCount].ProcessId = (ULONG)(ULONG_PTR)ProcessId;
//        g_EventQueue[g_EventCount].ParentId = 0;
//        g_EventQueue[g_EventCount].ThreadId = (ULONG)(ULONG_PTR)ThreadId;
//        g_EventQueue[g_EventCount].IsCreate = Create;
//        RtlZeroMemory(g_EventQueue[g_EventCount].ImageName, sizeof(WCHAR) * 260);
//        g_EventCount++;
//    }
//
//    ExReleaseFastMutex(&g_QueueLock);
//
//    if (Create)
//    {
//        DbgPrint(">>> Thread created: %u (Process %u)\n", (ULONG)(ULONG_PTR)ThreadId, (ULONG)(ULONG_PTR)ProcessId);
//    }
//    else {
//        DbgPrint(">>> Thread terminated: %u (Process %u)\n", (ULONG)(ULONG_PTR)ThreadId, (ULONG)(ULONG_PTR)ProcessId);
//    }
//}
//
//VOID DriverUnload(PDRIVER_OBJECT DriverObject)
//{
//    PsSetCreateProcessNotifyRoutine(ProcessNotifyRoutine, TRUE);
//    PsRemoveCreateThreadNotifyRoutine(ThreadNotifyRoutine);
//    IoDeleteSymbolicLink(&((UNICODE_STRING)RTL_CONSTANT_STRING(SYMLINK_NAME)));
//    IoDeleteDevice(DriverObject->DeviceObject);
//    DbgPrint("Driver unloaded.\n");
//}
//
//NTSTATUS DispatchCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
//{
//    UNREFERENCED_PARAMETER(DeviceObject);
//    Irp->IoStatus.Status = STATUS_SUCCESS;
//    Irp->IoStatus.Information = 0;
//    IoCompleteRequest(Irp, IO_NO_INCREMENT);
//    return STATUS_SUCCESS;
//}
//
//NTSTATUS DispatchIoctl(PDEVICE_OBJECT DeviceObject, PIRP Irp)
//{
//    UNREFERENCED_PARAMETER(DeviceObject);
//    PIO_STACK_LOCATION irpSp = IoGetCurrentIrpStackLocation(Irp);
//    NTSTATUS status = STATUS_SUCCESS;
//    ULONG outSize = irpSp->Parameters.DeviceIoControl.OutputBufferLength;
//    DbgPrint("DispatchIoctl: Code = 0x%X, OutputBufferLength = %lu\n", irpSp->Parameters.DeviceIoControl.IoControlCode, outSize);
//    if (irpSp->Parameters.DeviceIoControl.IoControlCode == IOCTL_GET_PROCINFO)
//    {
//        ExAcquireFastMutex(&g_QueueLock);
//        ULONG copySize = g_EventCount * sizeof(EVENT_INFO);
//        if (g_EventCount > 0)
//        {
//            if (outSize >= copySize)
//            {
//                RtlCopyMemory(Irp->AssociatedIrp.SystemBuffer, g_EventQueue, copySize);
//                Irp->IoStatus.Information = copySize;
//                g_EventCount = 0; // Reset queue after sending 
//                status = STATUS_SUCCESS;
//            }
//            else { // User buffer too small for available data 
//                Irp->IoStatus.Information = 0;
//                status = STATUS_BUFFER_TOO_SMALL;
//            }
//        }
//        else { // No data available — indicate success with zero bytes 
//            Irp->IoStatus.Information = 0;
//            status = STATUS_SUCCESS;
//        }
//
//        ExReleaseFastMutex(&g_QueueLock);
//    }
//    else {
//        status = STATUS_INVALID_DEVICE_REQUEST;
//        Irp->IoStatus.Information = 0;
//    }
//    Irp->IoStatus.Status = status;
//    IoCompleteRequest(Irp, IO_NO_INCREMENT);
//    return status;
//}
//
//NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
//{
//    DbgPrint("Inside the driver");
//    UNREFERENCED_PARAMETER(RegistryPath);
//    NTSTATUS status;
//    UNICODE_STRING devName = RTL_CONSTANT_STRING(DEVICE_NAME);
//    UNICODE_STRING symLink = RTL_CONSTANT_STRING(SYMLINK_NAME);
//    ExInitializeFastMutex(&g_QueueLock);
//    status = IoCreateDevice(DriverObject, 0, &devName, FILE_DEVICE_UNKNOWN, 0, FALSE, &g_DeviceObject);
//
//    if (!NT_SUCCESS(status))
//        return status;
//    status = IoCreateSymbolicLink(&symLink, &devName);
//    if (!NT_SUCCESS(status))
//    {
//        DbgPrint("Failed to create symbolic link: 0x%X\n", status);
//        IoDeleteDevice(g_DeviceObject);
//        return status;
//    }
//    DbgPrint("Created symbolic link successfully.\n");
//    for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; i++)
//        DriverObject->MajorFunction[i] = DispatchCreateClose;
//    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DispatchIoctl;
//    DriverObject->DriverUnload = DriverUnload; status = PsSetCreateProcessNotifyRoutine(ProcessNotifyRoutine, FALSE);
//    if (!NT_SUCCESS(status))
//    {
//        IoDeleteSymbolicLink(&symLink);
//        IoDeleteDevice(g_DeviceObject);
//        return status;
//    }
//    status = PsSetCreateThreadNotifyRoutine(ThreadNotifyRoutine);
//    DbgPrint("Driver loaded successfully.\n");
//
//    return STATUS_SUCCESS;
//}



//CODE USING EXTENDED VERSION OF THE API -> ACCESS DENIED WHEN STARTING SERVICE
#include <ntddk.h>
#include <ntstrsafe.h>

#define DEVICE_NAME     L"\\Device\\ProcMonDevice"
#define SYMLINK_NAME    L"\\DosDevices\\ProcMonLink"
#define IOCTL_GET_PROCINFO CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef enum _MON_EVENT_TYPE {
    EVENT_TYPE_PROCESS,
    EVENT_TYPE_THREAD
} MON_EVENT_TYPE;

typedef struct _EVENT_INFO {
    MON_EVENT_TYPE Type;
    ULONG ProcessId;
    ULONG ParentId;    // For threads, this is the owning process ID
    ULONG ThreadId;    // For process events, this will be 0
    BOOLEAN IsCreate;
    WCHAR ImageName[260]; // Unicode process image name
    WCHAR CommandLine[512];
} EVENT_INFO, * PEVENT_INFO;

#define MAX_EVENT_QUEUE 256
EVENT_INFO g_EventQueue[MAX_EVENT_QUEUE];
ULONG g_EventCount = 0;
FAST_MUTEX g_QueueLock;

PDEVICE_OBJECT g_DeviceObject = NULL;

/* -------------------------------------------------
 * Process Notification Routine (Using Ex variant)
 * ------------------------------------------------- */
VOID ProcessNotifyRoutineEx(
    PEPROCESS Process,
    HANDLE ProcessId,
    PPS_CREATE_NOTIFY_INFO CreateInfo
)
{
    UNREFERENCED_PARAMETER(Process);

    // Very small unconditional print so we know the routine is reached
    DbgPrint("ProcNotifyEx entered: PID=%u, CreateInfo=%p\n", (ULONG)(ULONG_PTR)ProcessId, CreateInfo);

    ExAcquireFastMutex(&g_QueueLock);

    if (g_EventCount < MAX_EVENT_QUEUE) {
        PEVENT_INFO e = &g_EventQueue[g_EventCount];

        e->Type = EVENT_TYPE_PROCESS;
        e->ProcessId = (ULONG)(ULONG_PTR)ProcessId;
        e->ThreadId = 0;
        RtlZeroMemory(e->ImageName, sizeof(e->ImageName));
        RtlZeroMemory(e->CommandLine, sizeof(e->CommandLine));

        if (CreateInfo) {
            e->IsCreate = TRUE;
            // ParentProcessId is the usual parent PID field
            e->ParentId = (ULONG)(ULONG_PTR)CreateInfo->ParentProcessId;

            // Only copy image name if it's available
            if (CreateInfo->ImageFileName && CreateInfo->FileOpenNameAvailable) {
                SIZE_T maxChars = ARRAYSIZE(e->ImageName) - 1;
                SIZE_T copyChars = CreateInfo->ImageFileName->Length / sizeof(WCHAR);
                if (copyChars > maxChars) copyChars = maxChars;

                RtlCopyMemory(e->ImageName,
                    CreateInfo->ImageFileName->Buffer,
                    copyChars * sizeof(WCHAR));
                e->ImageName[copyChars] = L'\0';
            }
            if (CreateInfo->CommandLine) {
                SIZE_T maxCmdChars = ARRAYSIZE(e->CommandLine) - 1;
                SIZE_T cmdChars = CreateInfo->CommandLine->Length / sizeof(WCHAR);
                if (cmdChars > maxCmdChars) cmdChars = maxCmdChars;

                RtlCopyMemory(e->CommandLine,
                    CreateInfo->CommandLine->Buffer,
                    cmdChars * sizeof(WCHAR));
                e->CommandLine[cmdChars] = L'\0';
            }

            DbgPrint(">>> Process created: PID=%u Parent=%u ImagePresent=%s CmdPresent=%s\n",
                e->ProcessId,
                e->ParentId,
                (e->ImageName[0] != L'\0') ? "YES" : "NO",
                (e->CommandLine[0] != L'\0') ? "YES" : "NO");
        }
        else {
            e->IsCreate = FALSE;
            e->ParentId = 0;
            DbgPrint(">>> Process terminated: PID=%u\n", e->ProcessId);
        }

        g_EventCount++;
    }
    else {
        DbgPrint("ProcNotifyEx: queue full, dropping event\n");
    }

    ExReleaseFastMutex(&g_QueueLock);
}

/* -------------------------------------------------
 * Thread Notification Routine
 * ------------------------------------------------- */
VOID ThreadNotifyRoutine(
    HANDLE ProcessId,
    HANDLE ThreadId,
    BOOLEAN Create
)
{
    ExAcquireFastMutex(&g_QueueLock);

    if (g_EventCount < MAX_EVENT_QUEUE) {
        g_EventQueue[g_EventCount].Type = EVENT_TYPE_THREAD;
        g_EventQueue[g_EventCount].ProcessId = (ULONG)(ULONG_PTR)ProcessId;
        g_EventQueue[g_EventCount].ParentId = 0;
        g_EventQueue[g_EventCount].ThreadId = (ULONG)(ULONG_PTR)ThreadId;
        g_EventQueue[g_EventCount].IsCreate = Create;
        RtlZeroMemory(g_EventQueue[g_EventCount].ImageName, sizeof(g_EventQueue[g_EventCount].ImageName));

        g_EventCount++;
    }

    ExReleaseFastMutex(&g_QueueLock);

    /*if (Create) {
        DbgPrint(">>> Thread created: %u (Process %u)\n",
            (ULONG)(ULONG_PTR)ThreadId,
            (ULONG)(ULONG_PTR)ProcessId);
    }
    else {
        DbgPrint(">>> Thread terminated: %u (Process %u)\n",
            (ULONG)(ULONG_PTR)ThreadId,
            (ULONG)(ULONG_PTR)ProcessId);
    }*/
}
VOID DriverUnload(PDRIVER_OBJECT DriverObject)
{
    PsSetCreateProcessNotifyRoutineEx(ProcessNotifyRoutineEx, TRUE);
    PsRemoveCreateThreadNotifyRoutine(ThreadNotifyRoutine);
    IoDeleteSymbolicLink(&((UNICODE_STRING)RTL_CONSTANT_STRING(SYMLINK_NAME)));
    IoDeleteDevice(DriverObject->DeviceObject);
    DbgPrint("Driver unloaded.\n");
}

NTSTATUS DispatchCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    UNREFERENCED_PARAMETER(DeviceObject);

    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

NTSTATUS DispatchIoctl(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    UNREFERENCED_PARAMETER(DeviceObject);

    PIO_STACK_LOCATION irpSp = IoGetCurrentIrpStackLocation(Irp);
    NTSTATUS status = STATUS_SUCCESS;
    ULONG outSize = irpSp->Parameters.DeviceIoControl.OutputBufferLength;

    DbgPrint("DispatchIoctl: Code = 0x%X, OutputBufferLength = %lu\n",
        irpSp->Parameters.DeviceIoControl.IoControlCode,
        outSize);

    if (irpSp->Parameters.DeviceIoControl.IoControlCode == IOCTL_GET_PROCINFO) {
        ExAcquireFastMutex(&g_QueueLock);

        // Protect against weird large multiplication (not likely here, but safe)
        SIZE_T entrySize = sizeof(EVENT_INFO);

        // If user didn't provide enough room even for one entry, signal that
        if (outSize < entrySize) {
            // No copy possible; indicate the buffer is too small
            Irp->IoStatus.Information = 0;
            status = STATUS_BUFFER_TOO_SMALL;
            ExReleaseFastMutex(&g_QueueLock);
        }
        else {
            // How many entries can the caller receive?
            ULONG maxEntries = (ULONG)(outSize / entrySize);

            if (g_EventCount == 0) {
                // Nothing to send
                Irp->IoStatus.Information = 0;
                status = STATUS_SUCCESS;
                ExReleaseFastMutex(&g_QueueLock);
            }
            else {
                // Number of entries we will copy this call
                ULONG entriesToCopy = (g_EventCount <= maxEntries) ? g_EventCount : maxEntries;
                ULONG copySize = entriesToCopy * (ULONG)entrySize;

                // Copy head of queue into user's SystemBuffer
                RtlCopyMemory(Irp->AssociatedIrp.SystemBuffer, g_EventQueue, copySize);
                Irp->IoStatus.Information = copySize;
                status = STATUS_SUCCESS;

                // Remove the copied entries from the queue (shift remainder down)
                if (entriesToCopy < g_EventCount) {
                    ULONG remaining = g_EventCount - entriesToCopy;
                    // Move remaining entries to front
                    RtlMoveMemory(g_EventQueue,
                        g_EventQueue + entriesToCopy,
                        remaining * entrySize);
                    g_EventCount = remaining;
                }
                else {
                    // all entries consumed
                    g_EventCount = 0;
                }

                ExReleaseFastMutex(&g_QueueLock);
            }
        }
    }
    else {
        status = STATUS_INVALID_DEVICE_REQUEST;
        Irp->IoStatus.Information = 0;
    }

    Irp->IoStatus.Status = status;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}


NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    UNREFERENCED_PARAMETER(RegistryPath);
    NTSTATUS status;
    UNICODE_STRING devName = RTL_CONSTANT_STRING(DEVICE_NAME);
    UNICODE_STRING symLink = RTL_CONSTANT_STRING(SYMLINK_NAME);

    DbgPrint("DriverEntry: Initializing driver...\n");

    ExInitializeFastMutex(&g_QueueLock);

    status = IoCreateDevice(DriverObject, 0, &devName, FILE_DEVICE_UNKNOWN, 0, FALSE, &g_DeviceObject);
    if (!NT_SUCCESS(status)) return status;

    status = IoCreateSymbolicLink(&symLink, &devName);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Failed to create symbolic link: 0x%X\n", status);
        IoDeleteDevice(g_DeviceObject);
        return status;
    }

    for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; i++)
        DriverObject->MajorFunction[i] = DispatchCreateClose;

    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DispatchIoctl;
    DriverObject->DriverUnload = DriverUnload;

    status = PsSetCreateProcessNotifyRoutineEx(ProcessNotifyRoutineEx, FALSE);
    DbgPrint("PsSetCreateProcessNotifyRoutineEx returned 0x%X\n", status);
    if (!NT_SUCCESS(status)) {
        IoDeleteSymbolicLink(&symLink);
        IoDeleteDevice(g_DeviceObject);
        return status;
    }

    status = PsSetCreateThreadNotifyRoutine(ThreadNotifyRoutine);
    DbgPrint("PsSetCreateThreadNotifyRoutine returned 0x%X\n", status);
    if (!NT_SUCCESS(status)) {
        PsSetCreateProcessNotifyRoutineEx(ProcessNotifyRoutineEx, TRUE);
        IoDeleteSymbolicLink(&symLink);
        IoDeleteDevice(g_DeviceObject);
        return status;
    }

    DbgPrint("Driver loaded successfully.\n");
    return STATUS_SUCCESS;
}

