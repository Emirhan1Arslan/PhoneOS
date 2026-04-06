/*
 * PhoneOS - Sanal Dosya Sistemi (VFS) Header
 * In-memory basit implementasyon (Phase 2)
 * eMMC FAT32 Phase 3'te eklenecek
 */

#ifndef _FS_H
#define _FS_H

#include "types.h"

/* Dosya tipleri */
#define FT_REG      0   /* Normal dosya */
#define FT_DIR      1   /* Dizin */
#define FT_DEV      2   /* Aygıt dosyası */

/* Açma bayrakları */
#define O_RDONLY    0x00
#define O_WRONLY    0x01
#define O_RDWR      0x02
#define O_CREAT     0x40
#define O_TRUNC     0x200
#define O_APPEND    0x400

/* Hata kodları */
#define FS_OK       0
#define FS_ENOENT  -2   /* Dosya yok */
#define FS_EEXIST  -17  /* Zaten var */
#define FS_EISDIR  -21  /* Dizin */
#define FS_ENOTDIR -20  /* Dizin değil */
#define FS_ENOSPC  -28  /* Yer yok */
#define FS_EBADF   -9   /* Geçersiz fd */
#define FS_ENOMEM  -12  /* Bellek yok */

/* Maksimum değerler */
#define FS_MAX_NAME     64
#define FS_MAX_PATH     256
#define FS_MAX_FILES    64
#define FS_MAX_FD       16
#define FS_MAX_DATA     (64 * 1024)  /* Dosya başına max: 64KB */

/* inode - dosya/dizin meta verisi */
struct inode {
    uint32_t    ino;            /* inode numarası */
    uint8_t     type;           /* FT_REG, FT_DIR, FT_DEV */
    uint32_t    size;           /* Boyut (byte) */
    char        name[FS_MAX_NAME];
    uint8_t    *data;           /* Dosya içeriği (dinamik) */
    uint32_t    data_cap;       /* Ayrılan boyut */
    struct inode *parent;
    struct inode *children;     /* Dizin içeriği (bağlı liste) */
    struct inode *next_sibling; /* Kardeş bağlantı */
    uint32_t    mode;
};

/* Açık dosya tanımlayıcısı */
struct file {
    struct inode *inode;
    uint32_t     pos;           /* Okuma/yazma konumu */
    int          flags;
    bool         used;
};

/* ============================================================
 * VFS API
 * ============================================================ */
void fs_init(void);

/* Dosya işlemleri */
int  fs_open(const char *path, int flags);
int  fs_close(int fd);
long fs_read(int fd, void *buf, size_t len);
long fs_write(int fd, const void *buf, size_t len);
long fs_seek(int fd, long offset, int whence);
int  fs_stat(const char *path, uint32_t *size_out, uint8_t *type_out);

/* Dizin işlemleri */
int  fs_mkdir(const char *path);
int  fs_rmdir(const char *path);
int  fs_unlink(const char *path);
int  fs_rename(const char *old, const char *new_name);

/* Yüksek seviye */
int  fs_create(const char *path, const void *data, size_t size);
int  fs_read_file(const char *path, void *buf, size_t buf_size, size_t *bytes_read);

/* Shell için listele */
void fs_ls(const char *path);

#endif /* _FS_H */
