/* ch06-drivers/filesystem/fs.h */
#ifndef FS_H
#define FS_H

#define FS_NAME_LEN   20
#define SECTOR_SIZE   512

int  fs_format(void);
int  fs_mount (void);
int  fs_create(const char *name);
int  fs_write (const char *name, const char *data, unsigned int len);
int  fs_read  (const char *name, char *buf, unsigned int buf_len);
int  fs_delete(const char *name);
void fs_list  (void);
int  fs_size  (const char *name);
int  fs_exists(const char *name);

#endif
