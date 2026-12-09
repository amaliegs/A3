#include <stdint.h>

uint16_t Mem[65536];

uint16_t Regs[16];

void simulate(uint16_t* Mem, uint16_t* Regs);
void PrintString(const char* str);
void Exit();

void init_mem(uint16_t* Mem) { // just an example. Will print fib(20). You can put a different MiniRISC program here.
    Mem[0] = 0xF200;
    Mem[1] = 0x0014;
    Mem[2] = 0xF10A;
    Mem[3] = 0x000D;
    Mem[4] = 0xF700;
    Mem[5] = 0x000B;
    Mem[6] = 0xA000;
    Mem[7] = 0xF700;
    Mem[8] = 0x000C;
    Mem[9] = 0xA000;
    Mem[10] = 0xF700;
    Mem[11] = 0x000A;
    Mem[12] = 0xA000;
    Mem[13] = 0xF300;
    Mem[14] = 0x0002;
    Mem[15] = 0xE223;
    Mem[16] = 0x002A;
    Mem[17] = 0xFFF1;
    Mem[18] = 0x0003;
    Mem[19] = 0xF1F9;
    Mem[20] = 0x0000;
    Mem[21] = 0xF2F9;
    Mem[22] = 0x0001;
    Mem[23] = 0xF221;
    Mem[24] = 0x0001;
    Mem[25] = 0xF10A;
    Mem[26] = 0x000D;
    Mem[27] = 0xF2F9;
    Mem[28] = 0x0002;
    Mem[29] = 0xF2F8;
    Mem[30] = 0x0001;
    Mem[31] = 0xF221;
    Mem[32] = 0x0002;
    Mem[33] = 0xF10A;
    Mem[34] = 0x000D;
    Mem[35] = 0xF3F8;
    Mem[36] = 0x0002;
    Mem[37] = 0x0223;
    Mem[38] = 0xF1F8;
    Mem[39] = 0x0000;
    Mem[40] = 0xFFF0;
    Mem[41] = 0x0003;
    Mem[42] = 0xF01A;
    Mem[43] = 0x0000;
}

void init_regs(uint16_t* Regs) {
  Regs[0] = 0;       // should appear always as 0
  Regs[15] = 0xFFFF; // stack pointer, should point to end of memory
}

void main() {
  init_mem(Mem);
  init_regs(Regs);
  simulate(Mem, Regs);
  // dont come her, but if we do
  PrintString("Simulation went to 0\n");
  Exit();
}

// little helpers
void syscall();
int eval_condition(int condition, uint16_t x, uint16_t y);

// Called one insn at a time to simulate it.
uint16_t simulate_insn(uint16_t PC, uint16_t* Mem, uint16_t* Regs) {

    uint16_t IR = Mem[PC];
    int d = 0xF & (IR >> 8);
    int a = 0xF & (IR >> 4);
    int b = 0xF & IR;
    int c = d;
    uint16_t NextPC = PC + 1;
    switch (IR >> 12) {
      case 0: Regs[d] = Regs[a] + Regs[b]; break;
      case 1: Regs[d] = Regs[a] - Regs[b]; break;
      case 2: Regs[d] = Regs[a] & Regs[b]; break;
      case 3: Regs[d] = Regs[a] | Regs[b]; break;
      case 4: Regs[d] = Regs[a] ^ Regs[b]; break;
      case 5: Regs[d] = Regs[a] << Regs[b]; break;
      case 6: Regs[d] = ((int16_t)Regs[a]) >>  Regs[b]; break;;
      case 7: Regs[d] = Regs[a] >> Regs[b]; break;
      case 8: Regs[d] = Mem[Regs[a] + Regs[b]]; break;
      case 9: Mem[Regs[a] + Regs[b]] = Regs[d]; break;
      case 0xA: syscall();
      case 0xB: case 0xC: break; case 0xD: break; // nop
      case 0xE: 
        NextPC = PC+2;
        if (eval_condition(c, Regs[a], Regs[b])) {
          uint16_t IR2 = Mem[PC+1];
          NextPC = IR2;
        }
        break;
      case 0xF: {
        uint16_t IR2 = Mem[PC+1]; NextPC = PC+2;
        switch (b) {
          case 0: Regs[d] = Regs[a] + IR2; break;
          case 1: Regs[d] = Regs[a] - IR2; break;
          case 2: Regs[d] = Regs[a] & IR2; break;
          case 3: Regs[d] = Regs[a] | IR2; break;
          case 4: Regs[d] = Regs[a] ^ IR2; break;
          case 5: Regs[d] = Regs[a] << IR2; break;
          case 6: Regs[d] = ((int16_t)Regs[a]) >> IR2; break;
          case 7: Regs[d] = Regs[a] >> IR2; break;
          case 8: Regs[d] = Mem[Regs[a] + IR2]; break;
          case 9: Mem[Regs[a] + IR2] = Regs[d]; break;
          case 0xA: if (d) Regs[d] = NextPC; NextPC = Regs[a] + IR2; break;
        }
      }
    }
    Regs[0] = 0; // r0 is always zero!
    return NextPC;
}

// little helper function for conditional jumps
int eval_condition(int condition, uint16_t x, uint16_t y) {
  switch(condition) {
    case 0 : return x == y;
    case 1 : return x != y;
    case 2 : return (int16_t)x < (int16_t)y;
    case 3 : return (int16_t)x >= (int16_t)y;
    case 4 : return x < y;
    case 5 : return x >= y;
  }
  return 0;
}

// Type of function simulating an instruction
typedef uint16_t (*sim_func)(uint16_t, uint16_t*, uint16_t*);

// Installed simulator functions - one entry for each possible instruction start address
sim_func simulators[65536];


// ======================= JIT: MiniRISC -> RISCV =======================
// Hver MiniRISC-instruktion oversaettes til en kort RISCV-sekvens som slutter med
// "ret" og har naeste PC i a0. Kaldkonvention: a0=PC, a1=Mem, a2=Regs.
// Kun t0-t2 bruges som arbejdsregistre (maa oedelaegges af kaldkonventionen).

enum { CODE_WORDS = 65536, MAX_INSN_WORDS = 16 };

static uint32_t code_buf[CODE_WORDS];
static uint32_t* emit = code_buf;

enum { X0 = 0, RA = 1, T0 = 5, T1 = 6, T2 = 7, A0 = 10, A1 = 11, A2 = 12 };
enum { OP_LOAD = 0x03, OP_IMM = 0x13, OP_STORE = 0x23, OP = 0x33, OP_LUI = 0x37, OP_BRANCH = 0x63 };
enum { LH = 1, LHU = 5, SH = 1 };

static void E(uint32_t w) { *emit++ = w; }

static uint32_t R_(int f7, int rs2, int rs1, int f3, int rd) {
  return (f7 << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | (rd << 7) | OP;
}
static uint32_t I_(int imm, int rs1, int f3, int rd, int opc) {
  return ((imm & 0xFFF) << 20) | (rs1 << 15) | (f3 << 12) | (rd << 7) | opc;
}
static uint32_t S_(int imm, int rs2, int rs1, int f3) {
  return (((imm >> 5) & 0x7F) << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | ((imm & 0x1F) << 7) | OP_STORE;
}
static uint32_t B_(int off, int rs2, int rs1, int f3) {
  return (((off >> 12) & 1) << 31) | (((off >> 5) & 0x3F) << 25) | (rs2 << 20) | (rs1 << 15) |
         (f3 << 12) | (((off >> 1) & 0xF) << 8) | (((off >> 11) & 1) << 7) | OP_BRANCH;
}

// rd = v  (v er en 16-bit konstant, 1-2 instruktioner)
static void li(int rd, uint32_t v) {
  int lo = v & 0xFFF;
  if (lo >= 0x800) lo -= 0x1000;
  uint32_t hi = (v - lo) >> 12;
  if (hi) {
    E((hi << 12) | (rd << 7) | OP_LUI);        // lui rd, hi
    if (lo) E(I_(lo, rd, 0, rd, OP_IMM));      // addi rd, rd, lo
  } else {
    E(I_(lo, X0, 0, rd, OP_IMM));              // addi rd, x0, lo
  }
}

// Returnerer det RISCV-register der indeholder MiniRISC-register r.
// r0 er altid 0, saa der bruges x0 direkte. Ellers loades Regs[r] ind i tmp.
static int src(int r, int tmp, int is_signed) {
  if (r == 0) return X0;
  E(I_(2 * r, A2, is_signed ? LH : LHU, tmp, OP_LOAD));
  return tmp;
}

// a0 = naeste PC, return
static void ret_with_pc(uint16_t pc) { li(A0, pc); E(0x00008067); } // jalr x0,0(ra)

static const int ALU_F3[8] = {0, 0, 7, 6, 4, 1, 5, 5};          // add sub and or xor sll srl/sra srl
static const int ALU_F7[8] = {0, 0x20, 0, 0, 0, 0, 0x20, 0};    // sub og sra har funct7=0x20

// Regs[d] = Regs[a] <op> (RISCV-register rb)
static void gen_alu(int op, int d, int a, int rb) {
  if (d == 0) return;                          // skrivning til r0 ignoreres
  int ra = src(a, T0, op == 6);                // asr kraever fortegns-udvidelse (lh)
  E(R_(ALU_F7[op], rb, ra, ALU_F3[op], T0));
  E(S_(2 * d, T0, A2, SH));                    // sh t0, 2d(a2)
}

// T0 = &Mem[(ra+rb) & 0xFFFF]
static void gen_addr(int ra, int rb) {
  E(R_(0, rb, ra, 0, T0));                     // add  t0, ra, rb
  E(I_(16, T0, 1, T0, OP_IMM));                // slli t0, t0, 16
  E(I_(15, T0, 5, T0, OP_IMM));                // srli t0, t0, 15   (=> (x&0xFFFF)*2)
  E(R_(0, A1, T0, 0, T0));                     // add  t0, t0, a1
}

// JIT-oversaetter: kaldes foerste gang en adresse udfoeres.
uint16_t jit_insn(uint16_t PC, uint16_t* Mem, uint16_t* Regs) {
  uint16_t IR = Mem[PC];
  int op = IR >> 12, d = (IR >> 8) & 0xF, a = (IR >> 4) & 0xF, b = IR & 0xF;

  // Syscalls overlades til den almindelige simulator. Samme hvis kodebufferen er fuld.
  if (op == 0xA || emit + MAX_INSN_WORDS > code_buf + CODE_WORDS) {
    simulators[PC] = &simulate_insn;
    return simulate_insn(PC, Mem, Regs);
  }

  uint32_t* start = emit;
  uint16_t IR2 = Mem[(uint16_t)(PC + 1)];      // konstant (bruges kun af E og F)

  if (op <= 7) {                               // add d,a,b osv.
    int rb = src(b, T1, 0);
    gen_alu(op, d, a, rb);
    ret_with_pc(PC + 1);
  } else if (op == 8) {                        // ld d,(a+b)
    if (d) {
      int ra = src(a, T0, 0), rb = src(b, T1, 0);
      gen_addr(ra, rb);
      E(I_(0, T0, LHU, T0, OP_LOAD));
      E(S_(2 * d, T0, A2, SH));
    }
    ret_with_pc(PC + 1);
  } else if (op == 9) {                        // st d,(a+b)
    int rv = src(d, T2, 0), ra = src(a, T0, 0), rb = src(b, T1, 0);
    gen_addr(ra, rb);
    E(S_(0, rv, T0, SH));
    ret_with_pc(PC + 1);
  } else if (op >= 0xB && op <= 0xD) {         // nop
    ret_with_pc(PC + 1);
  } else if (op == 0xE) {                      // jcc: c=d
    static const int BF3[6] = {0, 1, 4, 5, 6, 7};   // beq bne blt bge bltu bgeu
    if (d > 5) {
      ret_with_pc(PC + 2);                     // ukendt betingelse: aldrig opfyldt
    } else {
      int sgn = (d == 2 || d == 3);
      int ra = src(a, T0, sgn), rb = src(b, T1, sgn);
      uint32_t* br = emit;
      E(0);                                    // plads til branch (patches nedenfor)
      ret_with_pc(PC + 2);                     // ikke-taget
      *br = B_((emit - br) * 4, rb, ra, BF3[d]);
      ret_with_pc(IR2);                        // taget
    }
  } else {                                     // op == 0xF: instruktioner med konstant
    if (b <= 7) {
      li(T1, IR2);
      gen_alu(b, d, a, T1);
      ret_with_pc(PC + 2);
    } else if (b == 8) {                       // ld d,(a+i)
      if (d) {
        int ra = src(a, T0, 0);
        li(T1, IR2);
        gen_addr(ra, T1);
        E(I_(0, T0, LHU, T0, OP_LOAD));
        E(S_(2 * d, T0, A2, SH));
      }
      ret_with_pc(PC + 2);
    } else if (b == 9) {                       // st d,(a+i)
      int rv = src(d, T2, 0), ra = src(a, T0, 0);
      li(T1, IR2);
      gen_addr(ra, T1);
      E(S_(0, rv, T0, SH));
      ret_with_pc(PC + 2);
    } else if (b == 0xA) {                     // jmp d,a,i
      int ra = src(a, T0, 0);                  // Regs[a] laeses FOeR link skrives
      if (d) {
        li(T2, (uint16_t)(PC + 2));
        E(S_(2 * d, T2, A2, SH));
      }
      li(T1, IR2);
      E(R_(0, T1, ra, 0, A0));                 // a0 = Regs[a] + i
      E(I_(16, A0, 1, A0, OP_IMM));            // mask til 16 bit
      E(I_(16, A0, 5, A0, OP_IMM));
      E(0x00008067);                           // ret
    } else {
      ret_with_pc(PC + 2);                     // ukendt: som i simulate_insn
    }
  }

  simulators[PC] = (sim_func)start;            // naeste gang gaar vi direkte til koden
  return ((sim_func)start)(PC, Mem, Regs);     // og udfoer den nu
}
// ===================== slut paa JIT =====================

// Simulator main loop

int initialization_limit = 0;
void simulate(uint16_t* Mem, uint16_t* Regs) {
  uint16_t PC = 0;
  do {
    // initialize any needed part of the 'simulators' table
    while (initialization_limit <= PC) {
      simulators[initialization_limit++] = &jit_insn;
    }
    PC = (*simulators[PC])(PC, Mem, Regs);
  } while (PC); // jumping to 0 terminates...
}


//-------- Syscalls ------------

#if 1
// variant for CompSys simulator compiled with CompSys cross-compiler

#include "lib.h"
void PrintString(const char* str) { print_string(str);  }
void PrintNL() { PrintString("\n"); }
void PrintInt(int n) {
    char buffer[20]; // more than plenty
    uns_to_str(buffer, n);
    print_string(buffer);
}
void Exit() { terminate(-1); }

#else

// variant for running without simulation
#include <stdlib.h>
#include <stdio.h>
void PrintNL() { printf("\n"); }
void PrintInt(int num) { printf("%d", num); }
void PrintString(const char* str) { printf("%s", str); }
void Exit() { exit(-1); }
#endif


void syscall() {
  switch (Regs[7]) {
    case 12: PrintNL(); break;
    case 11: PrintInt(Regs[2]); break;
    case 10: PrintString("Exit called\n"); Exit(); break;
    default: PrintString("Unknown syscall\n"); Exit(); break;
  }
}
