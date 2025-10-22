#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdint>
#include <vector>
#include <string>
#include <cstring>

using namespace std;

// BASIC COLORS
#define CRESET      "\033[0m"

#define CBLACK      "\033[30m"
#define CRED        "\033[31m"
#define CGREEN      "\033[32m"
#define CYELLOW     "\033[33m"
#define CBLUE       "\033[34m"
#define CMAGENTA    "\033[35m"
#define CCYAN       "\033[36m"
#define CWHITE      "\033[37m"

// BRIGHT COLORS
#define CBLACK_B    "\033[90m"
#define CRED_B      "\033[91m"
#define CGREEN_B    "\033[92m"
#define CYELLOW_B   "\033[93m"
#define CBLUE_B     "\033[94m"
#define CMAGENTA_B  "\033[95m"
#define CCYAN_B     "\033[96m"
#define CWHITE_B    "\033[97m"

// BACKGROUND COLORS
#define BGBLACK     "\033[40m"
#define BGRED       "\033[41m"
#define BGGREEN     "\033[42m"
#define BGYELLOW    "\033[43m"
#define BGBLUE      "\033[44m"
#define BGMAGENTA   "\033[45m"
#define BGCYAN      "\033[46m"
#define BGWHITE     "\033[47m"

// BRIGHT BACKGROUND COLORS
#define BGBLACK_B   "\033[100m"
#define BGRED_B     "\033[101m"
#define BGGREEN_B   "\033[102m"
#define BGYELLOW_B  "\033[103m"
#define BGBLUE_B    "\033[104m"
#define BGMAGENTA_B "\033[105m"
#define BGCYAN_B    "\033[106m"
#define BGWHITE_B   "\033[107m"

// TEXT STYLES
#define CBOLD       "\033[1m"
#define CDIM        "\033[2m"
#define CITALIC     "\033[3m"
#define CUNDERLINE  "\033[4m"
#define CBLINK      "\033[5m"
#define CFASTBLINK  "\033[6m"
#define CREVERSE    "\033[7m"
#define CHIDDEN     "\033[8m"
#define CSTRIKE     "\033[9m"

// RESET STYLES
#define CRESET_ALL     "\033[0m"
#define CRESET_BOLD    "\033[21m"
#define CRESET_DIM     "\033[22m"
#define CRESET_ITALIC  "\033[23m"
#define CRESET_UNDER   "\033[24m"
#define CRESET_BLINK   "\033[25m"
#define CRESET_REVERSE "\033[27m"
#define CRESET_HIDDEN  "\033[28m"
#define CRESET_STRIKE  "\033[29m"


class JumpLabels{
    public:
        vector<int> Addresses;

        void AddAddress(int Address){
            Addresses.push_back(Address);
        }

        void HightlightJumpLabel(int Address){
            if (Address >= 10340){
                cout << CGREEN_B << "0x" << hex << Address << dec << CMAGENTA_B << " (" << (Address - 10340) << ")" << CRESET_ALL;
            }
            else {
                cout << "0x" << hex << Address << dec;
            }
        }
};

static JumpLabels DSMJumpLabels;

static bool PseudoOPFlag = false;

uint8_t GetByte(uint64_t Value, int Index) {
    return (Value >> ((7 - Index) * 8)) & 0xFF;
}

string RegName(uint8_t Register) {
    if (Register > 31) return "INVALID";
    return "\033[93mr" + to_string(Register) + "\033[0m";
}

double BitsToDouble(uint64_t Bits) {
    double DBits;
    memcpy(&DBits, &Bits, sizeof(DBits));
    return DBits;
}

float BitsToFloat(uint64_t bits) {
    uint32_t Bits32 = static_cast<uint32_t>(bits);
    float f;
    memcpy(&f, &Bits32, sizeof(f));
    return f;
}

void Disassemble(const vector<uint64_t>& program) {
    size_t ProgramCounter = 0;
    
    while (ProgramCounter < program.size()) {
        uint64_t Instructions = program[ProgramCounter];
        uint8_t Opcode = GetByte(Instructions, 0);

        bool FoundMatch = false;

        for (int i = 0; i < DSMJumpLabels.Addresses.size(); i ++){
            int JumpLabel = DSMJumpLabels.Addresses.at(i);

            if ((JumpLabel - 10340) == ProgramCounter){
                FoundMatch = true;
                break;
            }
        }

        if (FoundMatch){
            cout << CMAGENTA_B << setw(4) << setfill('0') << ProgramCounter << ": " << CRESET_ALL;
        }
        else {
            cout << CBLUE_B << setw(4) << setfill('0') << ProgramCounter << ": " << CRESET_ALL;
        }

        cout << CRED << "0x" << hex << setw(16) << setfill('0') << Instructions << dec << "  " << CRESET_ALL;
        

        ProgramCounter++;
        
        switch (Opcode) {
            case 40: { // ldr
                uint8_t Register = GetByte(Instructions, 1);
                uint64_t Value = program[ProgramCounter++];
                cout << "ldr " << RegName(Register) << ", 0x" << hex << Value << dec;

                if (PseudoOPFlag){
                    cout << "\n" << RegName(Register) <<  " = " << Value;
                }

                break;
            }
            
            case 12: { // lda
                uint8_t Bank = GetByte(Instructions, 1);
                uint8_t Register = GetByte(Instructions, 2);
                uint64_t Address = program[ProgramCounter++];
                cout << "lda " << (int)Bank << ", " << RegName(Register) << ", " << "0x" << hex << Address << dec; 

                if (PseudoOPFlag){
                    cout << "\n" << RegName(Register) <<  " = " << "BANK(" << int(Bank) << ")[" << "0x" << hex << Address << dec << "]";
                }


                break;
            }
            
            case 19: { // ldar
                uint8_t Bank = GetByte(Instructions, 1);
                uint8_t Reg1 = GetByte(Instructions, 2);
                uint8_t Reg2 = GetByte(Instructions, 3);
                cout << "ldar " << (int)Bank << ", " << RegName(Reg1) << ", " << RegName(Reg2);

                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) <<  " = " << "BANK(" << int(Bank) << ")[" << RegName(Reg2) << "]";
                }

                break;
            }
            
            case 13: { // sta
                uint8_t Bank = GetByte(Instructions, 1);
                uint8_t Register = GetByte(Instructions, 2);
                uint64_t Address = program[ProgramCounter++];
                cout << "sta " << (int)Bank << ", " << RegName(Register) << ", 0x" << hex << Address << dec;

                if (PseudoOPFlag){
                    cout << "\n" << "BANK(" << int(Bank) << ")[" << "0x" << hex << Address << dec << "]" << " = " << RegName(Register);
                }
                break;
            }
            
            case 20: { // star
                uint8_t Bank = GetByte(Instructions, 1);
                uint8_t Reg1 = GetByte(Instructions, 2);
                uint8_t Reg2 = GetByte(Instructions, 3);

                cout << "star " << (int)Bank << ", " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << "BANK(" << int(Bank) << ")[" << RegName(Reg2) << "]" << " = " << RegName(Reg1);
                }
                break;
            }
            
            case 23: { // cpr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "cpr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = " << RegName(Reg2);
                }
                break;
            }
            
            case 27: { // swapr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "swapr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << "swap(" << RegName(Reg1) << ", " << RegName(Reg2) << ")";
                }
                break;
            }
            
            case 28: { // fconv
                uint8_t Register = GetByte(Instructions, 1);
                cout << "fconv " << RegName(Register);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Register) << " = (float)" << RegName(Register);
                }
                break;
            }
            
            case 29: { // iconv
                uint8_t Register = GetByte(Instructions, 1);
                cout << "iconv " << RegName(Register);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Register) << " = (int)" << RegName(Register);
                }
                break;
            }
            
            case 14: { // pushr
                uint8_t Register = GetByte(Instructions, 1);
                cout << "pushr " << RegName(Register);
                
                if (PseudoOPFlag){
                    cout << "\n" << "push(" << RegName(Register) << ")";
                }
                break;
            }
            
            case 15: { // pullr
                uint8_t Register = GetByte(Instructions, 1);
                cout << "pullr " << RegName(Register);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Register) << " = pop()";
                }
                break;
            }
            
            case 16: { // pop
                cout << "pop";
                
                if (PseudoOPFlag){
                    cout << "\n" << "pop()";
                }
                break;
            }
            
            case 17: { // iaddr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "iaddr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " += " << RegName(Reg2);
                }
                break;
            }
            
            case 18: { // isubr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "isubr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " -= " << RegName(Reg2);
                }
                break;
            }
            
            case 57: { // imulr 
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);

                cout << "imulr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " *= " << RegName(Reg2);
                }
                break;
            }
            
            case 21: { // idivr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "idivr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " /= " << RegName(Reg2);
                }
                break;
            }
            
            case 22: { // faddr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "faddr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " += " << RegName(Reg2);
                }
                break;
            }
            
            case 24: { // fsubr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "fsubr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " -= " << RegName(Reg2);
                }
                break;
            }
            
            case 25: { // fmulr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "fmulr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " *= " << RegName(Reg2);
                }
                break;
            }
            
            case 26: { // fdivr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "fdivr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " /= " << RegName(Reg2);
                }
                break;
            }
            
            case 30: { // ivaddr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "ivaddr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") += vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 31: { // ivsubr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "ivsubr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") -= vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 32: { // ivmulr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "ivmulr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") *= vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 33: { // ivdivr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "ivdivr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") /= vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 34: { // fvaddr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "fvaddr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") += vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 35: { // fvsubr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "fvsubr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") -= vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 36: { // fvmulr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "fvmulr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") *= vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 37: { // fvdivr
                uint8_t r1 = GetByte(Instructions, 1);
                uint8_t r2 = GetByte(Instructions, 2);
                uint8_t r3 = GetByte(Instructions, 3);
                uint8_t r4 = GetByte(Instructions, 4);
                uint8_t r5 = GetByte(Instructions, 5);
                uint8_t r6 = GetByte(Instructions, 6);
                cout << "fvdivr " << RegName(r1) << ", " << RegName(r2) << ", " 
                     << RegName(r3) << ", " << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6);
                
                if (PseudoOPFlag){
                    cout << "\n" << "vec3(" << RegName(r1) << ", " << RegName(r2) << ", " << RegName(r3) 
                         << ") /= vec3(" << RegName(r4) << ", " << RegName(r5) << ", " << RegName(r6) << ")";
                }
                break;
            }
            
            case 38: { // jmp
                uint64_t Address = program[ProgramCounter++];
                cout << "jmp ";
                DSMJumpLabels.HightlightJumpLabel(Address);

                if (PseudoOPFlag){
                    cout << "\n" << "goto 0x" << hex << Address << dec;
                }
                break;
            }
            
            case 39: { // jmpr
                uint8_t Register = GetByte(Instructions, 1);
                cout << "jmpr " << RegName(Register);
                
                if (PseudoOPFlag){
                    cout << "\n" << "goto " << RegName(Register);
                }
                break;
            }
            
            case 41: { // ret
                cout << CYELLOW << "ret" << CRESET_ALL;

                if (PseudoOPFlag){
                    cout << "\n" << "return";
                }
                break;
            }
            
            case 42: { // call
                uint64_t Address = program[ProgramCounter++];
                cout << "call ";
                DSMJumpLabels.HightlightJumpLabel(Address);
                
                if (PseudoOPFlag){
                    cout << "\n" << "call(0x" << hex << Address << dec << ")";
                }
                break;
            }
            
            case 43: { // cmpr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "cmpr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << "compare(" << RegName(Reg1) << ", " << RegName(Reg2) << ")";
                }
                break;
            }
            
            case 44: { // bie
                uint64_t Address = program[ProgramCounter++];
                cout << "bie ";
                DSMJumpLabels.HightlightJumpLabel(Address);
                
                if (PseudoOPFlag){
                    cout << "\n" << "if (equal) goto 0x" << hex << Address << dec;
                }
                break;
            }
            
            case 45: { // bin
                uint64_t Address = program[ProgramCounter++];
                cout << "bin ";
                DSMJumpLabels.HightlightJumpLabel(Address);
                
                if (PseudoOPFlag){
                    cout << "\n" << "if (not equal) goto 0x" << hex << Address << dec;
                }
                break;
            }
            
            case 46: { // big
                uint64_t Address = program[ProgramCounter++];
                cout << "big ";
                DSMJumpLabels.HightlightJumpLabel(Address);
                
                if (PseudoOPFlag){
                    cout << "\n" << "if (greater) goto 0x" << hex << Address << dec;
                }
                break;
            }
            
            case 47: { // bil
                uint64_t Address = program[ProgramCounter++];
                cout << "bil ";
                DSMJumpLabels.HightlightJumpLabel(Address);
                
                if (PseudoOPFlag){
                    cout << "\n" << "if (less) goto 0x" << hex << Address << dec;
                }
                break;
            }
            
            case 48: { // bige
                uint64_t Address = program[ProgramCounter++];
                cout << "bige ";
                DSMJumpLabels.HightlightJumpLabel(Address);
                
                if (PseudoOPFlag){
                    cout << "\n" << "if (greater or equal) goto 0x" << hex << Address << dec;
                }
                break;
            }
            
            case 49: { // bile
                uint64_t Address = program[ProgramCounter++];
                cout << "bile ";
                DSMJumpLabels.HightlightJumpLabel(Address);
                
                if (PseudoOPFlag){
                    cout << "\n" << "if (less or equal) goto 0x" << hex << Address << dec;
                }
                break;
            }
            
            case 50: { // andr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                uint8_t Reg3 = GetByte(Instructions, 3);
                cout << "andr " << RegName(Reg1) << ", " << RegName(Reg2) << ", " << RegName(Reg3);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = " << RegName(Reg2) << " & " << RegName(Reg3);
                }
                break;
            }
            
            case 51: { // orr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                uint8_t Reg3 = GetByte(Instructions, 3);
                cout << "orr " << RegName(Reg1) << ", " << RegName(Reg2) << ", " << RegName(Reg3);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = " << RegName(Reg2) << " | " << RegName(Reg3);
                }
                break;
            }
            
            case 52: { // xorr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                uint8_t Reg3 = GetByte(Instructions, 3);
                cout << "xorr " << RegName(Reg1) << ", " << RegName(Reg2) << ", " << RegName(Reg3);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = " << RegName(Reg2) << " ^ " << RegName(Reg3);
                }
                break;
            }
            
            case 53: { // notr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                cout << "notr " << RegName(Reg1) << ", " << RegName(Reg2);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = ~" << RegName(Reg2);
                }
                break;
            }
            
            case 54: { // shlr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                uint8_t Reg3 = GetByte(Instructions, 3);
                cout << "shlr " << RegName(Reg1) << ", " << RegName(Reg2) << ", " << RegName(Reg3);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = " << RegName(Reg2) << " << " << RegName(Reg3);
                }
                break;
            }
            
            case 55: { // shrr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                uint8_t Reg3 = GetByte(Instructions, 3);
                cout << "shrr " << RegName(Reg1) << ", " << RegName(Reg2) << ", " << RegName(Reg3);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = " << RegName(Reg2) << " >> " << RegName(Reg3);
                }
                break;
            }
            
            case 56: { // sarr
                uint8_t Reg1 = GetByte(Instructions, 1);
                uint8_t Reg2 = GetByte(Instructions, 2);
                uint8_t Reg3 = GetByte(Instructions, 3);
                cout << "sarr " << RegName(Reg1) << ", " << RegName(Reg2) << ", " << RegName(Reg3);
                
                if (PseudoOPFlag){
                    cout << "\n" << RegName(Reg1) << " = (int64_t)" << RegName(Reg2) << " >> " << RegName(Reg3);
                }
                break;
            }
            
            default:
                cout << "UNKNOWN OPCODE " << (int)Opcode;
                break;
        }
        
        cout << "\n";
    }
}

void ScanJumpLabels(const vector<uint64_t>& ZSMProgam){
    size_t ProgramCounter = 0;
    
    while (ProgramCounter < ZSMProgam.size()) {
        uint64_t Instructions = ZSMProgam[ProgramCounter];
        uint8_t Opcode = GetByte(Instructions, 0);

        ProgramCounter++;
        
        switch (Opcode) {
            case 12:  // lda
            case 13:  // sta
            case 38:  // jmp
            case 42:  // call
            case 44:  // bie
            case 45:  // bin
            case 46:  // big
            case 47:  // bil
            case 48:  // bige
            case 49:  // bile
            {
                DSMJumpLabels.AddAddress(ZSMProgam[ProgramCounter++]);
                break;
            }

            default:
                break;
        }
    }
}

vector<uint64_t> LoadBinaryFile(const string& filename) {
    vector<uint64_t> ProgramV;
    
    ifstream PFile(filename, ios::binary);

    if (!PFile.is_open()) {
        cerr << "DSM Error: Could not open file '" << filename << "'\n";
        return ProgramV;
    }

    uint64_t Instructions;

    while (PFile.read(reinterpret_cast<char*>(&Instructions), sizeof(Instructions))) {
        ProgramV.push_back(Instructions);
    }
    
    PFile.close();
    
    cout << CGREEN_B << "Loaded " << ProgramV.size() << " instructions from '" << filename << "'\n";
    cout << CGREEN_B << "=======================================\n" << CRESET_ALL;

    return ProgramV;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << CRED << "Usage: " << argv[0] << " <ZVM_EXECUTABLE> <FLAGS>\n";
        cerr << CMAGENTA << "Example: " << argv[0] << " program.zx\n";
        return 1;
    }

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0) {
            PseudoOPFlag = true;
        }

        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "-help") == 0) {
            cerr << CRED << "Usage: " << argv[0] << " <ZVM_EXECUTABLE> <FLAGS>\n";
            cerr << CMAGENTA << "Example: " << argv[0] << " program.zx\n\n";
            cout << CBLUE << "--DSM Flags--\n";
            cout << CYELLOW << "-p : PSOP Highlighting\n";
            return 1;
        }
    }

    
    
    string Filename = argv[1];
    vector<uint64_t> Program = LoadBinaryFile(Filename);
    
    if (Program.empty()) {
        cerr << CRED << "Error: No instructions loaded or file is empty\n";
        return 1;
    }
    
    ScanJumpLabels(Program);
    Disassemble(Program);
    
    return 0;
}