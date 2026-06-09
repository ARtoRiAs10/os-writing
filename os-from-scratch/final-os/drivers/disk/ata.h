/* ch06-drivers/disk/ata.h */
#ifndef ATA_H
#define ATA_H

void init_ata  (void);
int  ata_identify(void);
int  ata_read  (unsigned int lba, unsigned char count, unsigned short *buf);
int  ata_write (unsigned int lba, unsigned char count, unsigned short *buf);

#define SECTOR_SIZE 512

#endif
