/*
 * PhoneOS - In-Memory Dosya Sistemi
 *
 * Basit bir hiyerarşik dosya sistemi.
 * Tüm veriler RAM'de tutulur (kalıcı değil - Phase 3'te eMMC eklenecek).
 *
 * Yapı:
 *   /
 *   ├── bin/       - Çalıştırılabilir dosyalar
 *   ├── dev/       - Aygıt dosyaları
 *   │   ├── uart0
 *   │   └── null
 *   ├── etc/       - Yapılandırma dosyaları
 *   ├── tmp/       - Geçici dosyalar
 *   └── proc/      - Sistem bilgileri
 */

#include "../include/fs.h"
#include "../include/kernel.h"
#include "../include/mm.h"
#include "../include/printk.h"

/* ============================================================
 * Global veri yapıları
 * ============================================================ */
static struct inode inode_pool[FS_MAX_FILES];
static struct file  fd_table[FS_MAX_FD];
static uint32_t     next_ino = 1;
static struct inode *root = NULL;

/* ============================================================
 * inode havuzu yönetimi
 * ============================================================ */
static struct inode *alloc_inode(void) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (inode_pool[i].ino == 0) {
            struct inode *n = &inode_pool[i];
            memset(n, 0, sizeof(*n));
            n->ino = next_ino++;
            return n;
        }
    }
    return NULL;
}

static void free_inode(struct inode *n) {
    if (n->data) kfree(n->data);
    memset(n, 0, sizeof(*n));
}

/* ============================================================
 * Yol ayrıştırma
 * "/a/b/c" -> ["a", "b", "c"]
 * ============================================================ */
static int split_path(const char *path, char parts[][FS_MAX_NAME], int max) {
    int n = 0;
    const char *p = path;
    if (*p == '/') p++;

    while (*p && n < max) {
        int len = 0;
        while (*p && *p != '/') {
            if (len < FS_MAX_NAME - 1)
                parts[n][len++] = *p;
            p++;
        }
        parts[n][len] = '\0';
        if (len > 0) n++;
        if (*p == '/') p++;
    }
    return n;
}

/* ============================================================
 * Dizin içinde isimle ara
 * ============================================================ */
static struct inode *dir_lookup(struct inode *dir, const char *name) {
    if (!dir || dir->type != FT_DIR) return NULL;
    struct inode *child = dir->children;
    while (child) {
        if (strcmp(child->name, name) == 0)
            return child;
        child = child->next_sibling;
    }
    return NULL;
}

/* ============================================================
 * Dizine çocuk ekle
 * ============================================================ */
static void dir_add(struct inode *dir, struct inode *child) {
    child->parent = dir;
    child->next_sibling = dir->children;
    dir->children = child;
}

/* ============================================================
 * Dizinden çocuk kaldır
 * ============================================================ */
static void dir_remove(struct inode *dir, struct inode *child) {
    struct inode **pp = &dir->children;
    while (*pp) {
        if (*pp == child) {
            *pp = child->next_sibling;
            child->next_sibling = NULL;
            child->parent = NULL;
            return;
        }
        pp = &(*pp)->next_sibling;
    }
}

/* ============================================================
 * Yola göre inode bul
 * ============================================================ */
static struct inode *path_lookup(const char *path) {
    if (!path || !root) return NULL;
    if (strcmp(path, "/") == 0) return root;

    char parts[16][FS_MAX_NAME];
    int  n = split_path(path, parts, 16);
    if (n == 0) return root;

    struct inode *cur = root;
    for (int i = 0; i < n; i++) {
        cur = dir_lookup(cur, parts[i]);
        if (!cur) return NULL;
    }
    return cur;
}

/* ============================================================
 * Üst dizini bul, son bileşeni ayır
 * ============================================================ */
static struct inode *path_lookup_parent(const char *path, const char **basename) {
    char parts[16][FS_MAX_NAME];
    int  n = split_path(path, parts, 16);
    if (n == 0) return NULL;

    *basename = NULL;
    /* Son bileşen basename */
    static char bn[FS_MAX_NAME];
    strncpy(bn, parts[n-1], FS_MAX_NAME);
    *basename = bn;

    if (n == 1) return root;

    struct inode *cur = root;
    for (int i = 0; i < n - 1; i++) {
        cur = dir_lookup(cur, parts[i]);
        if (!cur || cur->type != FT_DIR) return NULL;
    }
    return cur;
}

/* ============================================================
 * fs_init: Dosya sistemini başlat, temel dizinleri oluştur
 * ============================================================ */
void fs_init(void) {
    int i;

    /* Havuzları sıfırla */
    memset(inode_pool, 0, sizeof(inode_pool));
    memset(fd_table,   0, sizeof(fd_table));

    /* Root dizini oluştur */
    root = alloc_inode();
    root->type = FT_DIR;
    strncpy(root->name, "/", FS_MAX_NAME);
    root->parent = root;

    /* Temel dizinler */
    const char *dirs[] = {
        "/bin", "/dev", "/etc", "/tmp", "/proc", "/home", NULL
    };
    for (i = 0; dirs[i]; i++) {
        fs_mkdir(dirs[i]);
    }

    /* /dev/uart0 - seri port aygıtı */
    struct inode *uart = alloc_inode();
    uart->type = FT_DEV;
    strncpy(uart->name, "uart0", FS_MAX_NAME);
    dir_add(dir_lookup(root, "dev"), uart);

    /* /dev/null */
    struct inode *null_dev = alloc_inode();
    null_dev->type = FT_DEV;
    strncpy(null_dev->name, "null", FS_MAX_NAME);
    dir_add(dir_lookup(root, "dev"), null_dev);

    /* /etc/version */
    fs_create("/etc/version",
              "PhoneOS v0.1.0-alpha\n"
              "Huawei ALE-21 / Kirin 620\n",
              42);

    /* /etc/hostname */
    fs_create("/etc/hostname", "phoneos\n", 8);

    printk("[FS] In-memory dosya sistemi hazır\r\n");
}

/* ============================================================
 * fs_mkdir: Dizin oluştur
 * ============================================================ */
int fs_mkdir(const char *path) {
    const char *name;
    struct inode *parent = path_lookup_parent(path, &name);
    if (!parent) return FS_ENOENT;
    if (dir_lookup(parent, name)) return FS_EEXIST;

    struct inode *n = alloc_inode();
    if (!n) return FS_ENOMEM;
    n->type = FT_DIR;
    strncpy(n->name, name, FS_MAX_NAME);
    dir_add(parent, n);
    return FS_OK;
}

/* ============================================================
 * fs_create: Dosya oluştur ve içerik yaz (yüksek seviye)
 * ============================================================ */
int fs_create(const char *path, const void *data, size_t size) {
    const char *name;
    struct inode *parent = path_lookup_parent(path, &name);
    if (!parent) return FS_ENOENT;

    struct inode *n = dir_lookup(parent, name);
    if (!n) {
        n = alloc_inode();
        if (!n) return FS_ENOMEM;
        n->type = FT_REG;
        strncpy(n->name, name, FS_MAX_NAME);
        dir_add(parent, n);
    }

    if (size > 0 && data) {
        if (n->data) kfree(n->data);
        n->data = (uint8_t *)kmalloc(size);
        if (!n->data) return FS_ENOMEM;
        memcpy(n->data, data, size);
        n->size = (uint32_t)size;
        n->data_cap = (uint32_t)size;
    }
    return FS_OK;
}

/* ============================================================
 * fs_open: Dosya aç, fd döndür
 * ============================================================ */
int fs_open(const char *path, int flags) {
    struct inode *n = path_lookup(path);

    if (!n) {
        if (!(flags & O_CREAT)) return FS_ENOENT;
        /* Oluştur */
        int ret = fs_create(path, NULL, 0);
        if (ret < 0) return ret;
        n = path_lookup(path);
        if (!n) return FS_ENOENT;
    }

    /* Boş fd bul (0,1,2 ayrılmış - stdin/stdout/stderr) */
    for (int i = 3; i < FS_MAX_FD; i++) {
        if (!fd_table[i].used) {
            fd_table[i].inode = n;
            fd_table[i].pos   = (flags & O_APPEND) ? n->size : 0;
            fd_table[i].flags = flags;
            fd_table[i].used  = true;

            if (flags & O_TRUNC) {
                if (n->data) kfree(n->data);
                n->data = NULL;
                n->size = 0;
                n->data_cap = 0;
            }
            return i;
        }
    }
    return FS_EBADF;
}

/* ============================================================
 * fs_close: Dosyayı kapat
 * ============================================================ */
int fs_close(int fd) {
    if (fd < 0 || fd >= FS_MAX_FD || !fd_table[fd].used)
        return FS_EBADF;
    fd_table[fd].used = false;
    return FS_OK;
}

/* ============================================================
 * fs_read: Dosyadan oku
 * ============================================================ */
long fs_read(int fd, void *buf, size_t len) {
    if (fd < 0 || fd >= FS_MAX_FD || !fd_table[fd].used)
        return FS_EBADF;

    struct file  *f = &fd_table[fd];
    struct inode *n = f->inode;

    if (n->type != FT_REG) return FS_EBADF;
    if (!n->data || f->pos >= n->size) return 0;

    size_t avail = n->size - f->pos;
    size_t to_read = (len < avail) ? len : avail;
    memcpy(buf, n->data + f->pos, to_read);
    f->pos += (uint32_t)to_read;
    return (long)to_read;
}

/* ============================================================
 * fs_write: Dosyaya yaz
 * ============================================================ */
long fs_write(int fd, const void *buf, size_t len) {
    if (fd < 0 || fd >= FS_MAX_FD || !fd_table[fd].used)
        return FS_EBADF;

    struct file  *f = &fd_table[fd];
    struct inode *n = f->inode;

    if (n->type != FT_REG) return FS_EBADF;

    uint32_t new_end = f->pos + (uint32_t)len;
    if (new_end > n->data_cap) {
        /* Genişlet */
        uint32_t new_cap = new_end + 256;
        if (new_cap > FS_MAX_DATA) return FS_ENOSPC;
        uint8_t *new_data = (uint8_t *)kmalloc(new_cap);
        if (!new_data) return FS_ENOMEM;
        if (n->data) {
            memcpy(new_data, n->data, n->size);
            kfree(n->data);
        }
        n->data     = new_data;
        n->data_cap = new_cap;
    }

    memcpy(n->data + f->pos, buf, len);
    f->pos += (uint32_t)len;
    if (f->pos > n->size) n->size = f->pos;
    return (long)len;
}

/* ============================================================
 * fs_seek: Dosya konumunu değiştir
 * ============================================================ */
long fs_seek(int fd, long offset, int whence) {
    if (fd < 0 || fd >= FS_MAX_FD || !fd_table[fd].used)
        return FS_EBADF;

    struct file  *f = &fd_table[fd];
    long new_pos;

    switch (whence) {
    case 0: new_pos = offset; break;                        /* SEEK_SET */
    case 1: new_pos = (long)f->pos + offset; break;        /* SEEK_CUR */
    case 2: new_pos = (long)f->inode->size + offset; break;/* SEEK_END */
    default: return FS_EBADF;
    }

    if (new_pos < 0) return FS_EBADF;
    f->pos = (uint32_t)new_pos;
    return new_pos;
}

/* ============================================================
 * fs_unlink: Dosya sil
 * ============================================================ */
int fs_unlink(const char *path) {
    struct inode *n = path_lookup(path);
    if (!n) return FS_ENOENT;
    if (n->type == FT_DIR) return FS_EISDIR;
    dir_remove(n->parent, n);
    free_inode(n);
    return FS_OK;
}

/* ============================================================
 * fs_ls: Dizin içeriğini listele (shell için)
 * ============================================================ */
void fs_ls(const char *path) {
    struct inode *dir = path_lookup(path ? path : "/");
    if (!dir) { printk("ls: '%s': bulunamadı\r\n", path); return; }
    if (dir->type != FT_DIR) { printk("ls: '%s': dizin değil\r\n", path); return; }

    printk("\r\n%s:\r\n", dir->name);
    struct inode *child = dir->children;
    int count = 0;
    while (child) {
        if (child->type == FT_DIR)
            printk("  [DIR]  %s/\r\n", child->name);
        else if (child->type == FT_DEV)
            printk("  [DEV]  %s\r\n", child->name);
        else
            printk("  [FILE] %-20s %5u B\r\n", child->name, child->size);
        child = child->next_sibling;
        count++;
    }
    if (count == 0) printk("  (boş)\r\n");
    printk("\r\n");
}

/* ============================================================
 * fs_read_file: Tüm dosyayı oku
 * ============================================================ */
int fs_read_file(const char *path, void *buf, size_t buf_size, size_t *bytes_read) {
    int fd = fs_open(path, O_RDONLY);
    if (fd < 0) return fd;
    long n = fs_read(fd, buf, buf_size);
    fs_close(fd);
    if (bytes_read) *bytes_read = (n > 0) ? (size_t)n : 0;
    return (n >= 0) ? FS_OK : (int)n;
}

/* ============================================================
 * fs_stat: Dosya bilgisi
 * ============================================================ */
int fs_stat(const char *path, uint32_t *size_out, uint8_t *type_out) {
    struct inode *n = path_lookup(path);
    if (!n) return FS_ENOENT;
    if (size_out) *size_out = n->size;
    if (type_out) *type_out = n->type;
    return FS_OK;
}

int fs_rename(const char *old, const char *new_name) {
    struct inode *n = path_lookup(old);
    if (!n) return FS_ENOENT;
    const char *bn;
    path_lookup_parent(new_name, &bn);
    strncpy(n->name, bn, FS_MAX_NAME);
    return FS_OK;
}

int fs_rmdir(const char *path) {
    struct inode *n = path_lookup(path);
    if (!n) return FS_ENOENT;
    if (n->type != FT_DIR) return FS_ENOTDIR;
    if (n->children) return -39; /* ENOTEMPTY */
    dir_remove(n->parent, n);
    free_inode(n);
    return FS_OK;
}
