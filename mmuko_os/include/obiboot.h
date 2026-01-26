#ifndef OBIBOOT_H
#define OBIBOOT_H

#include <stdint.h>

/* NSIGII State Machine Constants */
#define NSIGII_YES 0x55
#define NSIGII_NO  0xAA
#define NSIGII_MAYBE 0x00

/* Quantum Spin States (half-spin polar coordinates) */
typedef enum {
    SPIN_NORTH = 0,      /* 0° - π/4 */
    SPIN_NORTHEAST = 1,  /* π/4 */
    SPIN_EAST = 2,       /* π/2 */
    SPIN_SOUTHEAST = 3,  /* 3π/4 */
    SPIN_SOUTH = 4,      /* π */
    SPIN_SOUTHWEST = 5,  /* 5π/4 */
    SPIN_WEST = 6,       /* 3π/2 */
    SPIN_NORTHWEST = 7   /* 7π/4 */
} SpinDirection;

/* Boot Sequence States */
typedef enum {
    STATE_SPARSE = 0,    /* Inactive - half spin allocated */
    STATE_ACTIVE = 1,    /* Active - full processing */
    STATE_REMEMBER = 2,  /* Memory state preservation */
    STATE_VERIFY = 3     /* NSIGII verification */
} BootState;

/* RIFT Header (8 bytes) */
typedef struct __attribute__((packed)) {
    uint8_t magic[4];    /* "NXOB" - OBINEXUS reversed */
    uint8_t version;     /* 0x01 */
    uint8_t reserved;    /* 0x00 */
    uint8_t checksum;    /* XOR of all bytes */
    uint8_t flags;       /* Boot flags */
} RIFTHeader;

/* Qubit Representation (8 qubits = 1 byte) */
typedef struct {
    uint8_t spin_direction;  /* 0-7 for 8 compass directions */
    uint8_t half_spin;       /* π/4 unit rotations */
    uint8_t state;           /* SPARSE/ACTIVE/REMEMBER */
} Qubit;

/* Ring Boot State Machine */
typedef struct {
    BootState current_state;
    BootState previous_state;
    uint8_t transition_count;
    uint8_t verification_code;  /* NSIGII_YES/NO/MAYBE */
} RingBootMachine;

/* Function Declarations */
void obiboot_init(void);
void obiboot_sequence_start(void);
uint8_t nsigii_verify(RingBootMachine *machine);
void transition_state(RingBootMachine *machine, BootState new_state);
void half_spin_allocate(Qubit *q, SpinDirection dir);
void print_boot_message(const char *msg);
void halt_with_code(uint8_t code);

/* Auxiliary Star Sequences */
#define AUX_NOISE_STOP  0x00  /* No noise, stop */
#define AUX_NOISE_START 0x01  /* Noise, start */
#define AUX_HALF_NORTH  0x02  /* Half spin north */
#define AUX_HALF_EAST   0x03  /* Half spin east */

/* MUCO Boot Sequence Patterns */
#define MUCO_PATTERN_0 0x00   /* 0, half, ox, no noise, stop */
#define MUCO_PATTERN_1 0x55   /* Northeast, half spin */
#define MUCO_PATTERN_2 0xAA   /* Southwest, full spin */

#endif /* OBIBOOT_H */