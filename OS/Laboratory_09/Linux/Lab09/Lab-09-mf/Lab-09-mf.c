#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kprobes.h>
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/time.h>
#include <linux/timekeeping.h>
#include <linux/version.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Lab-09-mf: File creation and deletion monitor");
MODULE_VERSION("1.0");


// Извлечение указателя на struct dentry из регистров процессора с учётом версии ядра
static struct dentry* GetDentryFromRegs(struct pt_regs* regs)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 12, 0)
    // В ядрах >= 5.12 dentry передаётся 3-м аргументом (после mnt_idmap/user_namespace и dir)
#if defined(CONFIG_X86_64)
    return (struct dentry*)regs->dx;
#elif defined(CONFIG_ARM64)
    return (struct dentry*)regs->regs[2];
#else
    return NULL;
#endif
#else
    // В ядрах < 5.12 dentry передаётся 2-м аргументом (после dir)
#if defined(CONFIG_X86_64)
    return (struct dentry*)regs->si;
#elif defined(CONFIG_ARM64)
    return (struct dentry*)regs->regs[1];
#else
    return NULL;
#endif
#endif
}


// Извлечение dentry для security_inode_create(dir, dentry, mode) — 2-й аргумент
static struct dentry* GetCreateDentryFromRegs(struct pt_regs* regs)
{
#if defined(CONFIG_X86_64)
    return (struct dentry*)regs->si;
#elif defined(CONFIG_ARM64)
    return (struct dentry*)regs->regs[1];
#else
    return NULL;
#endif
}


// Запись события (тип операции, время, имя файла) в системный журнал ядра
static void WriteKernelLog(const char* operation_type, struct dentry* file_dentry)
{
    struct timespec64 current_time;
    struct tm time_fields;
    char path_buffer[256];
    char* file_path = NULL;

    if (file_dentry == NULL)
    {
        return;
    }

    ktime_get_real_ts64(&current_time);
    time64_to_tm(current_time.tv_sec, -sys_tz.tz_minuteswest * 60, &time_fields);

    file_path = dentry_path_raw(file_dentry, path_buffer, sizeof(path_buffer));
    if (IS_ERR(file_path))
    {
        file_path = (char*)file_dentry->d_name.name;
    }

    pr_info("Lab-09-mf: [%02d.%02d.%04ld %02d:%02d:%02d] %s | %s\n",
            time_fields.tm_mday,
            time_fields.tm_mon + 1,
            time_fields.tm_year + 1900,
            time_fields.tm_hour,
            time_fields.tm_min,
            time_fields.tm_sec,
            operation_type,
            file_path);
}


// Перехватчик создания файла (security_inode_create)
static int PreVfsCreate(struct kprobe* probe, struct pt_regs* regs)
{
    struct dentry* target_dentry = GetCreateDentryFromRegs(regs);
    WriteKernelLog("CREATE", target_dentry);
    return 0;
}


// Перехватчик удаления файла (vfs_unlink)
static int PreVfsUnlink(struct kprobe* probe, struct pt_regs* regs)
{
    struct dentry* target_dentry = GetDentryFromRegs(regs);
    WriteKernelLog("DELETE", target_dentry);
    return 0;
}


// Описатели точек перехвата kprobe
static struct kprobe create_probe = {
    .symbol_name = "security_inode_create",
    .pre_handler = PreVfsCreate
};

static struct kprobe unlink_probe = {
    .symbol_name = "vfs_unlink",
    .pre_handler = PreVfsUnlink
};


static int __init Lab09ModuleInit(void)
{
    int status = 0;

    // Регистрация перехватчика создания файлов
    status = register_kprobe(&create_probe);
    if (status < 0)
    {
        pr_err("Lab-09-mf: ошибка register_kprobe для security_inode_create (%d)\n", status);
        return status;
    }

    // Регистрация перехватчика удаления файлов
    status = register_kprobe(&unlink_probe);
    if (status < 0)
    {
        pr_err("Lab-09-mf: ошибка register_kprobe для vfs_unlink (%d)\n", status);
        unregister_kprobe(&create_probe);
        return status;
    }

    pr_info("Lab-09-mf: модуль ядра успешно загружен.\n");
    return 0;
}


static void __exit Lab09ModuleExit(void)
{
    unregister_kprobe(&unlink_probe);
    unregister_kprobe(&create_probe);

    pr_info("Lab-09-mf: модуль ядра выгружен.\n");
}


module_init(Lab09ModuleInit);
module_exit(Lab09ModuleExit);
