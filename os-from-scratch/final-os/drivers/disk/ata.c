/* ============================================================
 * ch06-drivers/disk/ata.c
 * ATA (IDE) Hard Disk Driver — PIO (Programmed I/O) mode
 *
 * ATA I/O PORTS (Primary bus):
 *   0x1F0 = Data register        (16-bit R/W)
 *   0x1F1 = Error / Features
 *   0x1F2 = Sector count
 *   0x1F3 = LBA low  (bits 0-7)
 *   0x1F4 = LBA mid  (bits 8-15)
 *   0x1F5 = LBA high (bits 16-23)
 *   0x1F6 = Drive/Head select + LBA bits 24-27
 *   0x1F7 = Status (read) / Command (write)
 *
 * LBA ADDRESSING:
 *   28-bit Linear Block Address — simpler than CHS.
 *   Block 0 = MBR, Block 1 = first sector after boot, etc.
 *   Each block = 512 bytes.
 *
 * STATUS REGISTER BITS:
 *   Bit 0: ERR  - Error occurred
 *   Bit 3: DRQ  - Drive ready to transfer data
 *   Bit 7: BSY  - Drive is busy
 * ============================================================ */

#include "ata.h"
#include "../low_level.h"
#include "../screen/screen.h"

/* ATA Primary Bus I/O ports */
#define ATA_DATA        0x1F0
#define ATA_ERROR       0x1F1
#define ATA_SECTOR_CNT  0x1F2
#define ATA_LBA_LOW     0x1F3
#define ATA_LBA_MID     0x1F4
#define ATA_LBA_HIGH    0x1F5
#define ATA_DRIVE_HEAD  0x1F6
#define ATA_STATUS      0x1F7
#define ATA_COMMAND     0x1F7

/* ATA Commands */
#define ATA_CMD_READ_PIO  0x20
#define ATA_CMD_WRITE_PIO 0x30
#define ATA_CMD_FLUSH     0xE7
#define ATA_CMD_IDENTIFY  0xEC

/* Status bits */
#define ATA_SR_BSY  0x80
#define ATA_SR_DRQ  0x08
#define ATA_SR_ERR  0x01

/* Wait until BSY clears and DRQ (or ERR) sets */
static int ata_wait(void) {
    unsigned char status;
    int timeout = 100000;

    /* Wait for BSY to clear */
    do {
        status = port_byte_in(ATA_STATUS);
        timeout--;
        if (timeout <= 0) {
            print("[ATA] Timeout waiting for BSY to clear!\n");
            return -1;
        }
    } while (status & ATA_SR_BSY);

    /* Check for errors */
    if (status & ATA_SR_ERR) {
        print("[ATA] Error bit set in status!\n");
        return -1;
    }

    return 0;
}

/* Wait for DRQ (data ready) */
static int ata_wait_drq(void) {
    unsigned char status;
    int timeout = 100000;
    do {
        status = port_byte_in(ATA_STATUS);
        if (status & ATA_SR_ERR) return -1;
        timeout--;
        if (timeout <= 0) return -1;
    } while (!(status & ATA_SR_DRQ));
    return 0;
}

/* ---- Public API ---- */

/* Read 'count' sectors starting at LBA address into buf.
 * Returns 0 on success, -1 on error.                        */
int ata_read(unsigned int lba, unsigned char count, unsigned short *buf) {
    if (ata_wait() < 0) return -1;

    /* Select master drive, LBA mode, upper 4 bits of LBA */
    port_byte_out(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));

    port_byte_out(ATA_SECTOR_CNT, count);
    port_byte_out(ATA_LBA_LOW,   (unsigned char)( lba        & 0xFF));
    port_byte_out(ATA_LBA_MID,   (unsigned char)((lba >>  8) & 0xFF));
    port_byte_out(ATA_LBA_HIGH,  (unsigned char)((lba >> 16) & 0xFF));

    port_byte_out(ATA_COMMAND, ATA_CMD_READ_PIO);

    unsigned int i, s;
    for (s = 0; s < count; s++) {
        if (ata_wait_drq() < 0) {
            print("[ATA] Read DRQ timeout!\n");
            return -1;
        }
        /* Read 256 words (512 bytes) per sector */
        for (i = 0; i < 256; i++) {
            buf[s * 256 + i] = port_word_in(ATA_DATA);
        }
    }
    return 0;
}

/* Write 'count' sectors from buf starting at LBA address.
 * Returns 0 on success, -1 on error.                        */
int ata_write(unsigned int lba, unsigned char count, unsigned short *buf) {
    if (ata_wait() < 0) return -1;

    port_byte_out(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
    port_byte_out(ATA_SECTOR_CNT, count);
    port_byte_out(ATA_LBA_LOW,   (unsigned char)( lba        & 0xFF));
    port_byte_out(ATA_LBA_MID,   (unsigned char)((lba >>  8) & 0xFF));
    port_byte_out(ATA_LBA_HIGH,  (unsigned char)((lba >> 16) & 0xFF));
    port_byte_out(ATA_COMMAND, ATA_CMD_WRITE_PIO);

    unsigned int i, s;
    for (s = 0; s < count; s++) {
        if (ata_wait_drq() < 0) {
            print("[ATA] Write DRQ timeout!\n");
            return -1;
        }
        for (i = 0; i < 256; i++) {
            port_word_out(ATA_DATA, buf[s * 256 + i]);
        }
    }

    /* Flush write cache */
    port_byte_out(ATA_COMMAND, ATA_CMD_FLUSH);
    ata_wait();
    return 0;
}

/* Identify the ATA device — returns 1 if drive present, 0 if not */
int ata_identify(void) {
    port_byte_out(ATA_DRIVE_HEAD, 0xA0);  /* Select master */
    port_byte_out(ATA_SECTOR_CNT, 0);
    port_byte_out(ATA_LBA_LOW,   0);
    port_byte_out(ATA_LBA_MID,   0);
    port_byte_out(ATA_LBA_HIGH,  0);
    port_byte_out(ATA_COMMAND, ATA_CMD_IDENTIFY);

    unsigned char status = port_byte_in(ATA_STATUS);
    if (status == 0) {
        print("[ATA] No drive detected.\n");
        return 0;
    }

    /* Wait until BSY clears */
    while (port_byte_in(ATA_STATUS) & ATA_SR_BSY);

    /* Check mid/high LBA for non-ATA device */
    if (port_byte_in(ATA_LBA_MID) || port_byte_in(ATA_LBA_HIGH)) {
        print("[ATA] Non-ATA device (ATAPI?).\n");
        return 0;
    }

    if (ata_wait_drq() < 0) {
        print("[ATA] IDENTIFY failed.\n");
        return 0;
    }

    /* Read 256 words of identification data */
    unsigned short identity[256];
    unsigned int i;
    for (i = 0; i < 256; i++) {
        identity[i] = port_word_in(ATA_DATA);
    }

    (void)identity; /* presence check only; data not decoded yet */
    print("[ATA] Drive detected.\n");
    return 1;
}

void init_ata(void) {
    print("Initialising ATA driver...\n");
    if (ata_identify()) {
        print("[ATA] Primary master drive ready.\n");
    }
}
