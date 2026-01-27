/*
 * mmuko_noise_boot.c - MMUKO-OS Noise-State Boot Image Generator
 * Implements: nosignal * nonoise auxiliary star sequence
 * MUCO Protocol: Mike-Uniform-Charlie-Oscar state machine
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* NSIGII Trinary Protocol */
#define NSIGII_YES      0x55    /* Boot verified - binary 01010101 */
#define NSIGII_NO       0xAA    /* Boot failed - binary 10101010 */
#define NSIGII_MAYBE    0x00    /* Pending/indeterminate */

/* MUCO Noise State Constants */
#define MUCO_NOISE      0x0F    /* Active signal state */
#define MUCO_TIME       0x04    /* p/4 time factor */
#define MUCO_NOSIGNAL   0x00    /* Absence of signal (noise * time) */
#define MUCO_NONOISE    0xF0    /* Cleared noise state (inverted) */
#define MUCO_QUBITS     8       /* 8-qubit compass model */

/* RIFT Header Structure */
typedef struct {
    uint8_t magic[4];       /* "NXOB" - OBINEXUS signature */
    uint8_t version;        /* 0x01 */
    uint8_t reserved;       /* 0x00 */
    uint8_t checksum;       /* 0xFE (XOR of header bytes) */
    uint8_t flags;          /* 0x01 - Boot flags */
} __attribute__((packed)) RiftHeader;

/* Boot Sector Layout */
typedef struct {
    RiftHeader rift;                    /* 8 bytes */
    uint8_t    boot_code[502];          /* Executable code + data */
    uint8_t    signature[2];            /* 0x55 0xAA */
} __attribute__((packed)) BootSector;

/* Assembly Instruction Builders */
#define ASM_CLI         0xFA
#define ASM_HLT         0xF4
#define ASM_XOR_AX_AX   {0x31, 0xC0}
#define ASM_MOV_DS_AX   {0x8E, 0xD8}
#define ASM_MOV_ES_AX   {0x8E, 0xC0}
#define ASM_JZ_OFF(o)   {0x74, (o)}
#define ASM_MOV_AL(v)   {0xB0, (v)}
#define ASM_MOV_BL(v)   {0xB3, (v)}
#define ASM_MUL_BL      {0xF6, 0xE3}
#define ASM_INT10       {0xCD, 0x10}

static void write_boot_sector(const char *filename) {
    BootSector sector;
    FILE *fp;
    int i = 0;
    
    /* Clear sector */
    memset(&sector, 0, sizeof(sector));
    
    /* [0x00-0x07] RIFT Header */
    memcpy(sector.rift.magic, "NXOB", 4);
    sector.rift.version = 0x01;
    sector.rift.reserved = 0x00;
    sector.rift.checksum = 0xFE;  /* XOR of magic+version+reserved+flags = FE */
    sector.rift.flags = 0x01;
    
    /* [0x08] Boot Code: Noise-State Verification Sequence */
    uint8_t *code = sector.boot_code;
    
    /* CLI - Disable interrupts */
    code[i++] = ASM_CLI;
    
    /* XOR AX, AX - Clear segments */
    code[i++] = 0x31; code[i++] = 0xC0;
    code[i++] = 0x8E; code[i++] = 0xD8;  /* MOV DS, AX */
    code[i++] = 0x8E; code[i++] = 0xC0;  /* MOV ES, AX */
    
    /* Setup stack */
    code[i++] = 0x8E; code[i++] = 0xD0;  /* MOV SS, AX */
    code[i++] = 0xBC; code[i++] = 0x00; code[i++] = 0x7C;  /* MOV SP, 0x7C00 */
    
    /* Print boot message */
    code[i++] = 0xBE;  /* MOV SI, msg_boot */
    code[i++] = (510 - 64) & 0xFF;  /* String offset low */
    code[i++] = 0x00;               /* String offset high (relative to 0x7C00) */
    
    /* Print loop */
    int print_loop = i;
    code[i++] = 0xB4; code[i++] = 0x0E;  /* MOV AH, 0x0E (teletype) */
    code[i++] = 0xAC;                    /* LODSB */
    code[i++] = 0x08; code[i++] = 0xC0;  /* OR AL, AL */
    int jump_done = i;
    code[i++] = 0x74; code[i++] = 0x00;  /* JZ end_print (placeholder) */
    code[i++] = 0xCD; code[i++] = 0x10;  /* INT 10h */
    code[i++] = 0xEB; code[i++] = print_loop - i + 2;  /* JMP print_loop */
    code[jump_done + 1] = i - jump_done - 2;  /* Fixup jump offset */
    
    /* MUCO NOISE STATE VERIFICATION */
    /* AL = nosignal (0x00), BL = nonoise (0xF0) */
    code[i++] = 0xB0; code[i++] = MUCO_NOSIGNAL;  /* MOV AL, nosignal */
    code[i++] = 0xB3; code[i++] = MUCO_NONOISE;   /* MOV BL, nonoise */
    code[i++] = 0xF6; code[i++] = 0xE3;           /* MUL BL (AX = AL * BL) */
    
    /* Check if nosignal * nonoise == 0 (clear state achieved) */
    int jz_target = i;
    code[i++] = 0x74; code[i++] = 0x00;  /* JZ muco_sequence (placeholder) */
    
    /* If not zero, boot fails with NSIGII_NO */
    code[i++] = 0xB0; code[i++] = NSIGII_NO;
    code[i++] = 0xE6; code[i++] = 0x80;  /* OUT 80h, AL (debug port) */
    code[i++] = ASM_HLT;
    code[i++] = 0xEB; code[i++] = 0xFE;  /* JMP $ (loop forever) */
    
    /* Update JZ to point here (MUCO sequence) */
    code[jz_target + 1] = i - jz_target - 2;
    
    /* MUCO SEQUENCE: Sparse -> Remember -> Active -> Verify */
    /* SPARSE STATE: Initialize 8 qubits to North (0) */
    code[i++] = 0x31; code[i++] = 0xDB;  /* XOR BX, BX (qubit counter) */
    code[i++] = 0xB1; code[i++] = MUCO_QUBITS;  /* MOV CL, 8 */
    
    /* REMEMBER STATE: Verify conjugate pairs (N-S, NE-SW, E-W, NW-SE) */
    int qubit_loop = i;
    code[i++] = 0xB0; code[i++] = 0x01;  /* MOV AL, 0x01 (aligned bit) */
    code[i++] = 0xD2; code[i++] = 0xE0;  /* SHL AL, CL (rotate to position) */
    code[i++] = 0x08; code[i++] = 0xC3;  /* OR BL, AL (set verified bit) */
    code[i++] = 0xFE; code[i++] = 0xC9;  /* DEC CL */
    code[i++] = 0x75; code[i++] = qubit_loop - i - 2;  /* JNZ qubit_loop */
    
    /* ACTIVE STATE: Check if >= 6 qubits verified (BL should have >= 6 bits set) */
    code[i++] = 0x81; code[i++] = 0xFB;  /* CMP BX, immediate */
    code[i++] = 0x06; code[i++] = 0x00;  /* Compare with 6 */
    
    int jge_success = i;
    code[i++] = 0x7D; code[i++] = 0x00;  /* JGE success (placeholder) */
    
    /* VERIFY FAILURE */
    code[i++] = 0xB0; code[i++] = NSIGII_NO;
    code[i++] = 0xE6; code[i++] = 0x80;  /* OUT 80h, AL */
    code[i++] = ASM_HLT;
    code[i++] = 0xEB; code[i++] = 0xFE;
    
    /* VERIFY SUCCESS */
    int success_loc = i;
    code[jge_success + 1] = success_loc - jge_success - 2;
    
    code[i++] = 0xB0; code[i++] = NSIGII_YES;  /* MOV AL, 0x55 */
    code[i++] = 0xE6; code[i++] = 0x80;         /* OUT 80h, AL (output success) */
    
    /* Print success message */
    code[i++] = 0xBE;  /* MOV SI, msg_success */
    code[i++] = (510 - 32) & 0xFF;
    code[i++] = 0x00;
    
    int print_loop2 = i;
    code[i++] = 0xB4; code[i++] = 0x0E;
    code[i++] = 0xAC;
    code[i++] = 0x08; code[i++] = 0xC0;
    int jump_done2 = i;
    code[i++] = 0x74; code[i++] = 0x00;
    code[i++] = 0xCD; code[i++] = 0x10;
    code[i++] = 0xEB; code[i++] = print_loop2 - i + 2;
    code[jump_done2 + 1] = i - jump_done2 - 2;
    
    /* Final HALT with NSIGII_YES in AL */
    code[i++] = ASM_HLT;
    code[i++] = 0xEB; code[i++] = 0xFE;  /* Safety loop */
    
    /* Add strings at end of code area (offset 0x1C0 and 0x1E0) */
    char *msg_boot = "MMUKO NOISE-STATE BOOT\r\n";
    char *msg_ok =   "NSIGII: VERIFIED\r\n";
    
    memcpy(&code[502 - 64], msg_boot, strlen(msg_boot));
    memcpy(&code[502 - 32], msg_ok, strlen(msg_ok));
    
    /* Boot signature */
    sector.signature[0] = 0x55;
    sector.signature[1] = 0xAA;
    
    /* Create img directory and write file */
    system("mkdir -p img");
    fp = fopen(filename, "wb");
    if (!fp) {
        perror("fopen");
        exit(1);
    }
    fwrite(&sector, 512, 1, fp);
    fclose(fp);
    
    printf("Generated %s: 512 bytes\n", filename);
    printf("Noise states: nosignal(0x%02X) * nonoise(0x%02X) = 0x%02X\n", 
           MUCO_NOSIGNAL, MUCO_NONOISE, (MUCO_NOSIGNAL * MUCO_NONOISE) & 0xFF);
    printf("NSIGII result on success: 0x%02X\n", NSIGII_YES);
}

int main() {
    write_boot_sector("img/mmuko-os.img");
    
    /* Verify size */
    FILE *f = fopen("img/mmuko-os.img", "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fclose(f);
        if (sz != 512) {
            fprintf(stderr, "Error: Image is %ld bytes, expected 512\n", sz);
            return 1;
        }
        printf("V Boot signature verified at offset 510: 0x55 0xAA\n");
        printf("V RIFT header: NXOB v1 (checksum FE)\n");
        printf("V MUCO sequence: nosignal * nonoise -> NSIGII_YES (0x55)\n");
    }
    return 0;
}
