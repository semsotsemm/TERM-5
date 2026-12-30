#include <fltKernel.h>
#include <ntstrsafe.h>


PDRIVER_OBJECT global_driver_object = NULL;
PFLT_FILTER global_filter_handle = NULL;


DRIVER_INITIALIZE DriverEntry;
NTSTATUS FilterUnload(FLT_FILTER_UNLOAD_FLAGS flags);

FLT_PREOP_CALLBACK_STATUS PreCreate(
    PFLT_CALLBACK_DATA data,
    PCFLT_RELATED_OBJECTS flt_objects,
    PVOID* completion_context
);

FLT_POSTOP_CALLBACK_STATUS PostCreate(
    PFLT_CALLBACK_DATA data,
    PCFLT_RELATED_OBJECTS flt_objects,
    PVOID completion_context,
    FLT_POST_OPERATION_FLAGS flags
);

FLT_PREOP_CALLBACK_STATUS PreCleanup(
    PFLT_CALLBACK_DATA data,
    PCFLT_RELATED_OBJECTS flt_objects,
    PVOID* completion_context
);


const FLT_OPERATION_REGISTRATION filter_callbacks[] = {
    {
        IRP_MJ_CREATE,
        0,
        PreCreate,
        PostCreate
    },
    {
        IRP_MJ_CLEANUP,
        0,
        PreCleanup,
        NULL
    },
    { IRP_MJ_OPERATION_END }
};


const FLT_REGISTRATION filter_registration = {
    sizeof(FLT_REGISTRATION),
    FLT_REGISTRATION_VERSION,
    0,
    NULL,
    filter_callbacks,
    FilterUnload,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};


VOID WriteSystemLog(PCWSTR operation_type, PCUNICODE_STRING file_name)
{
    LARGE_INTEGER system_time;
    LARGE_INTEGER local_time;
    TIME_FIELDS time_fields;

    KeQuerySystemTime(&system_time);
    ExSystemTimeToLocalTime(&system_time, &local_time);
    RtlTimeToTimeFields(&local_time, &time_fields);


    WCHAR log_message[96];
    NTSTATUS status = RtlStringCchPrintfW(
        log_message,
        RTL_NUMBER_OF(log_message),
        L"[%02hd.%02hd.%04hd %02hd:%02hd:%02hd] %ws | %wZ",
        time_fields.Day,
        time_fields.Month,
        time_fields.Year,
        time_fields.Hour,
        time_fields.Minute,
        time_fields.Second,
        operation_type,
        file_name
    );

    if (!NT_SUCCESS(status) && status != STATUS_BUFFER_OVERFLOW)
    {
        return;
    }


    DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "Lab-09-mf: %ws\n", log_message);


    if (global_driver_object == NULL)
    {
        return;
    }

    size_t msg_chars = 0;
    if (!NT_SUCCESS(RtlStringCchLengthW(log_message, RTL_NUMBER_OF(log_message), &msg_chars)))
    {
        return;
    }

    size_t max_string_bytes = ERROR_LOG_MAXIMUM_SIZE - sizeof(IO_ERROR_LOG_PACKET);
    size_t msg_bytes = (msg_chars + 1) * sizeof(WCHAR);

    if (msg_bytes > max_string_bytes)
    {
        size_t max_chars = (max_string_bytes / sizeof(WCHAR)) - 1;
        log_message[max_chars] = L'\0';
        msg_bytes = (max_chars + 1) * sizeof(WCHAR);
    }

    UCHAR packet_size = (UCHAR)(sizeof(IO_ERROR_LOG_PACKET) + msg_bytes);
    PIO_ERROR_LOG_PACKET log_packet = (PIO_ERROR_LOG_PACKET)IoAllocateErrorLogEntry(
        global_driver_object,
        packet_size
    );

    if (log_packet == NULL)
    {
        return;
    }

    RtlZeroMemory(log_packet, sizeof(IO_ERROR_LOG_PACKET));
    log_packet->ErrorCode = 0x40000001L; 
    log_packet->NumberOfStrings = 1;
    log_packet->StringOffset = sizeof(IO_ERROR_LOG_PACKET);

    RtlCopyMemory(
        (PUCHAR)log_packet + sizeof(IO_ERROR_LOG_PACKET),
        log_message,
        msg_bytes
    );

    IoWriteErrorLogEntry(log_packet);
}


FLT_PREOP_CALLBACK_STATUS PreCreate(
    PFLT_CALLBACK_DATA data,
    PCFLT_RELATED_OBJECTS flt_objects,
    PVOID* completion_context
)
{
    UNREFERENCED_PARAMETER(data);
    UNREFERENCED_PARAMETER(flt_objects);
    UNREFERENCED_PARAMETER(completion_context);

    return FLT_PREOP_SUCCESS_WITH_CALLBACK;
}


FLT_POSTOP_CALLBACK_STATUS PostCreate(
    PFLT_CALLBACK_DATA data,
    PCFLT_RELATED_OBJECTS flt_objects,
    PVOID completion_context,
    FLT_POST_OPERATION_FLAGS flags
)
{
    UNREFERENCED_PARAMETER(flt_objects);
    UNREFERENCED_PARAMETER(completion_context);


    if (!NT_SUCCESS(data->IoStatus.Status) || data->IoStatus.Information != FILE_CREATED)
    {
        return FLT_POSTOP_FINISHED_PROCESSING;
    }


    PFLT_FILE_NAME_INFORMATION file_name_info = NULL;
    NTSTATUS status = FltGetFileNameInformation(
        data,
        FLT_FILE_NAME_NORMALIZED | FLT_FILE_NAME_QUERY_DEFAULT,
        &file_name_info
    );

    if (NT_SUCCESS(status))
    {
        FltParseFileNameInformation(file_name_info);
        WriteSystemLog(L"CREATE", &file_name_info->Name);
        FltReleaseFileNameInformation(file_name_info);
    }

    return FLT_POSTOP_FINISHED_PROCESSING;
}


FLT_PREOP_CALLBACK_STATUS PreCleanup(
    PFLT_CALLBACK_DATA data,
    PCFLT_RELATED_OBJECTS flt_objects,
    PVOID* completion_context
)
{
    UNREFERENCED_PARAMETER(completion_context);

    if (flt_objects->FileObject == NULL)
    {
        return FLT_PREOP_SUCCESS_NO_CALLBACK;
    }


    FILE_STANDARD_INFORMATION standard_info;
    RtlZeroMemory(&standard_info, sizeof(standard_info));

    // Запрашиваем метаданыне файла 
    NTSTATUS status = FltQueryInformationFile(
        flt_objects->Instance,
        flt_objects->FileObject,
        &standard_info,
        sizeof(standard_info),
        FileStandardInformation,
        NULL
    );

    BOOLEAN is_deleting = flt_objects->FileObject->DeletePending || (NT_SUCCESS(status) && standard_info.DeletePending);

    if (!is_deleting || standard_info.Directory)
    {
        return FLT_PREOP_SUCCESS_NO_CALLBACK;
    }


    PFLT_FILE_NAME_INFORMATION file_name_info = NULL;
    status = FltGetFileNameInformation(
        data,
        FLT_FILE_NAME_NORMALIZED | FLT_FILE_NAME_QUERY_DEFAULT,
        &file_name_info
    );

    if (NT_SUCCESS(status))
    {
        FltParseFileNameInformation(file_name_info);
        WriteSystemLog(L"DELETE", &file_name_info->Name);
        FltReleaseFileNameInformation(file_name_info);
    }

    return FLT_PREOP_SUCCESS_NO_CALLBACK;
}


NTSTATUS FilterUnload(FLT_FILTER_UNLOAD_FLAGS flags)
{
    UNREFERENCED_PARAMETER(flags);

    DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "Lab-09-mf: выгрузка драйвера.\n");

    if (global_filter_handle != NULL)
    {
        FltUnregisterFilter(global_filter_handle);
        global_filter_handle = NULL;
    }

    return STATUS_SUCCESS;
}


NTSTATUS DriverEntry(PDRIVER_OBJECT driver_object, PUNICODE_STRING registry_path)
{
    UNREFERENCED_PARAMETER(registry_path);

    global_driver_object = driver_object;


    NTSTATUS status = FltRegisterFilter(driver_object, &filter_registration, &global_filter_handle);
    if (!NT_SUCCESS(status))
    {
        DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "Lab-09-mf: ошибка FltRegisterFilter (0x%08X).\n", status);
        return status;
    }


    // Запуск перехвата файловых операций
    status = FltStartFiltering(global_filter_handle);
    if (!NT_SUCCESS(status))
    {
        DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "Lab-09-mf: ошибка FltStartFiltering (0x%08X).\n", status);
        FltUnregisterFilter(global_filter_handle);
        global_filter_handle = NULL;
        return status;
    }

    DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "Lab-09-mf: драйвер успешно загружен.\n");
    return STATUS_SUCCESS;
}
