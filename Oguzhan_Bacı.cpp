#include <iostream>
#include <fstream>
#include <string>
#include <vector>

using namespace std;

const int REGISTER_COUNT = 6; 
const int MEMORY_SIZE = 100;  

class CPU {
public:

    CPU(const string& filename, int opt) {
        option = opt;
        programCounter = 1; 
        halted = false;

        for (int i = 0; i < REGISTER_COUNT; ++i) {
            registers[i] = 0;
        }
        for (int i = 0; i < MEMORY_SIZE; ++i) {
            memory[i] = 0;
        }
        readFile(filename);
    }

    void run() {
        while (!halted && programCounter > 0 && programCounter <= (int)program.size()) {
            
            int index = programCounter - 1;
            const string& currentLine = program[index];

            if (option == 1 || option == 2) {
                cout << trim(currentLine) << endl;
            }

            executeInstruction(currentLine);

            if (!halted) {
                if (option == 1) {
                    printRegisters();
                } else if (option == 2) {
                    printRegisters();
                    printMemory();
                }
            }
        }
    }

private:
    int registers[REGISTER_COUNT];
    int memory[MEMORY_SIZE];
    vector<string> program;

    int programCounter;
    int option;
    bool halted;

    void readFile(const string& filename) {
        ifstream file(filename.c_str());

        if (!file.is_open()) {
            cerr << "HATA: Dosya acilamadi: " << filename << endl;
            halted = true;
            return;
        }
        
        string line;
        int lineCount = 0;
        while (getline(file, line) && lineCount < 500) {
            program.push_back(line);
            lineCount++;
        }
        
        if(lineCount >= 500 && getline(file, line)) {
            cerr << "UYARI: Program 500 satirdan uzun. Sadece ilk 500 satir islenecek." << endl;
        }

        file.close();

        if (program.empty()) {
            cerr << "HATA: Program dosyasinda komut bulunamadi." << endl;
            halted = true;
        }
    }

    void executeInstruction(const string& line) {
        string command, op1, op2;

        if (!parseInstruction(line, command, op1, op2)) {
            cerr << "HATA (Satir " << programCounter << "): Komut ayristirma hatasi." << endl;
            halted = true;
            return;
        }

        if (command.empty()) {
            programCounter++;
            return;
        }

        int nextPC = programCounter + 1;
        bool isValidOp1 = true;
        bool isValidOp2 = true;

        if (command == "MOV") {
            int destReg = -1, destMem = -1;
            int srcReg = -1, srcMem = -1, srcConst = 0;
            
            destReg = getRegistersIndex(op1, isValidOp1);
            if (!isValidOp1) { // Register deðilse, memory mi diye bak
                destMem = getMemoryAddress(op1, isValidOp1);
            }
            if (!isValidOp1) { 
                cerr << "HATA (Satir " << programCounter << "): MOV komutu icin gecersiz hedef islenen: " << op1 << endl;
                halted = true;
                return;
            }

            srcReg = getRegistersIndex(op2, isValidOp2);
            if (!isValidOp2) { // Register deðilse, memory mi diye bak
                srcMem = getMemoryAddress(op2, isValidOp2);
            }
            if (!isValidOp2) { 
                srcConst = parseConstant(op2, isValidOp2);
            }
            if (!isValidOp2) { 
                cerr << "HATA (Satir " << programCounter << "): MOV komutu icin gecersiz kaynak islenen: " << op2 << endl;
                halted = true;
                return;
            }

         
            if (destReg != -1) { 
                if (srcReg != -1)       registers[destReg] = registers[srcReg]; 
                else if (srcMem != -1)  registers[destReg] = memory[srcMem];   
                else                    registers[destReg] = srcConst;          
            
            } else if (destMem != -1) { 
                if (srcReg != -1)       memory[destMem] = registers[srcReg];   
                else if (srcMem != -1) { 
                    cerr << "HATA (Satir " << programCounter << "): Gecersiz komut (MOV address, address)." << endl;
                    halted = true;
                }
                else                    memory[destMem] = srcConst;            
            }


        } else if (command == "ADD") {
            int destReg = getRegistersIndex(op1, isValidOp1);
            if(destReg == -1) {
                cerr << "HATA (Satir " << programCounter << "): ADD komutu icin hedef bir kayitci olmalidir: " << op1 << endl;
                halted = true;
            } else {
                int srcReg = getRegistersIndex(op2, isValidOp2);
                int srcMem = -1;
                int srcConst = 0;

                if (!isValidOp2) srcMem = getMemoryAddress(op2, isValidOp2);
                if (!isValidOp2) srcConst = parseConstant(op2, isValidOp2);

                if (!isValidOp2) {
                     cerr << "HATA (Satir " << programCounter << "): ADD komutunda gecersiz kaynak islenen: " << op2 << endl;
                     halted = true;
                } else {
                    if (srcReg != -1)       registers[destReg] += registers[srcReg];
                    else if (srcMem != -1)  registers[destReg] += memory[srcMem];
                    else                    registers[destReg] += srcConst;
                }
            }

        } else if (command == "SUB") {
            int destReg = getRegistersIndex(op1, isValidOp1);
            if(destReg == -1) {
                cerr << "HATA (Satir " << programCounter << "): SUB komutu icin hedef bir kayitci olmalidir: " << op1 << endl;
                halted = true;
            } else {
                int srcReg = getRegistersIndex(op2, isValidOp2);
                int srcMem = -1;
                int srcConst = 0;

                if (!isValidOp2) srcMem = getMemoryAddress(op2, isValidOp2);
                if (!isValidOp2) srcConst = parseConstant(op2, isValidOp2);
                
                if (!isValidOp2) {
                     cerr << "HATA (Satir " << programCounter << "): SUB komutunda gecersiz kaynak islenen: " << op2 << endl;
                     halted = true;
                } else {
                    if (srcReg != -1)       registers[destReg] -= registers[srcReg];
                    else if (srcMem != -1)  registers[destReg] -= memory[srcMem];
                    else                    registers[destReg] -= srcConst;
                }
            }
        
        } else if (command == "PRN") {
            int srcReg = getRegistersIndex(op1, isValidOp1);
            int srcMem = -1;
            int srcConst = 0;

            if (!isValidOp1) srcMem = getMemoryAddress(op1, isValidOp1);
            if (!isValidOp1) srcConst = parseConstant(op1, isValidOp1);

            if (!isValidOp1) {
                cerr << "HATA (Satir " << programCounter << "): PRN komutunda gecersiz islenen: " << op1 << endl;
                halted = true;
            } else {
                if (srcReg != -1)       cout << registers[srcReg] << endl << endl;
                else if (srcMem != -1)  cout << memory[srcMem] << endl << endl;
                else                    cout << srcConst << endl << endl;
            }

        } else if (command == "INP") {
            int destReg = getRegistersIndex(op1, isValidOp1);
            if(destReg == -1) {
                cerr << "HATA (Satir " << programCounter << "): INP komutu icin hedef bir kayitci olmalidir: " << op1 << endl;
                halted = true;
            } else {
                cout << "Girdi bekleniyor (Tek tamsayi): ";
                int inputValue;
                cin >> inputValue;
                
                if(cin.fail()){
                    cin.clear();
                    cin.ignore(10000,'\n');
                    cerr << "HATA (Satir " << programCounter << "): INP giris hatasi. Gecerli bir tamsayi girilmedi." << endl;
                    halted = true;
                } else {
                    registers[destReg] = inputValue;
                    cin.ignore(10000,'\n');
                }
            }

        } else if (command == "JMP") {
            if(op2.empty()) { // JMP lineAddress
                int lineAddr = parseConstant(op1, isValidOp1);
                if(!isValidOp1) {
                    cerr << "HATA (Satir " << programCounter << "): JMP komutunda satir adresi gecersiz." << endl;
                    halted = true;
                } else {
                    nextPC = lineAddr;
                }
            } else { // JMP reg, lineAddress
                int regIndex = getRegistersIndex(op1, isValidOp1);
                int lineAddr = parseConstant(op2, isValidOp2);

                if(regIndex == -1) {
                    cerr << "HATA (Satir " << programCounter << "): JMP komutunda kayitci gecersiz." << endl;
                    halted = true;
                } else if (!isValidOp2) {
                    cerr << "HATA (Satir " << programCounter << "): JMP komutunda satir adresi gecersiz." << endl;
                    halted = true;
                } else {
                    if(registers[regIndex] == 0) {
                        nextPC = lineAddr;
                    }
                }
            }
            
        } else if (command == "JPN") {
            int regIndex = getRegistersIndex(op1, isValidOp1);
            int lineAddr = parseConstant(op2, isValidOp2);

            if(regIndex == -1) {
                cerr << "HATA (Satir " << programCounter << "): JPN komutunda kayitci gecersiz." << op1 << endl;
                halted = true;
            } else if (!isValidOp2) {
                cerr << "HATA (Satir " << programCounter << "): JPN komutunda satir adresi gecersiz." << op2 << endl;
                halted = true;
            } else {
                if(registers[regIndex] <= 0) {
                    nextPC = lineAddr;
                }
            }

        } else if (command == "HLT") {
            cout << "Program sonlandi (HLT)." << endl;
            printRegisters();
            printMemory();
            halted = true;
            
        } else {
            cerr << "HATA (Satir " << programCounter << "): Bilinmeyen komut: " << command << endl;
            halted = true;
        }

        if(!halted && (command == "JMP" || command == "JPN")) {
            if (nextPC < 1 || nextPC > (int)program.size()) {
                cerr << "HATA (Satir " << programCounter << "): Gecersiz atlama adresi: " << nextPC << endl;
                halted = true;
            }
        }
        
        if (!halted) {
            programCounter = nextPC;
        }
    }

  
    int parseConstant(const string& str, bool& isValid) {
        isValid = true;
        int value = 0;
        bool isNegative = false;
        string numStr = str;
        
        if (numStr.empty()) {
            isValid = false;
            return 0;
        }

        if (numStr[0] == '-') {
            isNegative = true;
            numStr = numStr.substr(1);
        }

        if (numStr.empty()) {
            isValid = false;
            return 0;
        }

        for (size_t i = 0; i < numStr.length(); i++) { // tam sayý çevir
            char c = numStr[i];
            if (c >= '0' && c <= '9') {
                value = value * 10 + (c - '0');
            } else {
                isValid = false;
                return 0;
            }
        }
        isValid = true; 
        return isNegative ? -value : value;
    }


    int getMemoryAddress(const string& memName, bool& isValid) {
        if (memName.length() > 1 && memName[0] == '#') {
            string addrStr = memName.substr(1);
            bool numValid = false;
            int address = parseConstant(addrStr, numValid);

            if (numValid) {
                if (address >= 0 && address < MEMORY_SIZE) {
                    isValid = true;
                    return address;
                } else {
                    cerr << "HATA: Gecersiz bellek adresi (0-99 arasi olmali): " << memName << endl;
                    isValid = false;
                    return -1;
                }
            }
        }
        isValid = false;
        return -1;
    }


    int getRegistersIndex(const string& regName, bool& isValid) {
        string upperRegName = regName;
        for(size_t i = 0; i < upperRegName.length(); ++i) {
            if(upperRegName[i] >= 'a' && upperRegName[i] <= 'z') {
                upperRegName[i] -= ('a' - 'A');
            }
        }

        if (upperRegName.length() == 2 && upperRegName[0] == 'R' && upperRegName[1] >= '1' && upperRegName[1] <= '6') {
            isValid = true;
            return upperRegName[1] - '1';
        }
        isValid = false;
        return -1;
    }

    bool parseInstruction(const string& line, string& command, string& op1, string& op2) {
        string temp = line;

        size_t commentPos = temp.find(';');
        if (commentPos != string::npos) {
            temp = temp.substr(0, commentPos);
        }
        temp = trim(temp);

        if (temp.empty()) {
            command = "";
            return true;
        }

        size_t firstSpace = temp.find_first_of(" \t");
        if (firstSpace != string::npos) {
            command = temp.substr(0, firstSpace);
            temp = temp.substr(firstSpace);
        } else {
            command = temp;
            temp = "";
        }
        command = trim(command);

        for (size_t i = 0; i < command.length(); i++) {
            char& c = command[i];
            if (c >= 'a' && c <= 'z') {
                c -= ('a' - 'A');
            }
        }
        temp = trim(temp);

        size_t commaPos = temp.find(',');
        if (commaPos != string::npos) {
            op1 = temp.substr(0, commaPos);
            op2 = temp.substr(commaPos + 1);
            op1 = trim(op1);
            op2 = trim(op2);
        } else {
            op1 = temp;
            op2 = "";
            op1 = trim(op1);
        }
        

        op1 = trim(op1);
        op2 = trim(op2);
        
        return true;
    }


    string trim(const string& str) {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (string::npos == first) {
            return "";
        }
        size_t last = str.find_last_not_of(" \t\r\n");
        return str.substr(first, (last - first + 1));
    }


    void printRegisters() {
        cout << "Registers: ";
        for(int i = 0; i < REGISTER_COUNT; ++i) {
            cout << "R" << (i+1) << " = " << registers[i] << " ";
        }
        cout << endl;
    }


    void printMemory() {
        cout << "Memory:" << endl;
        for (int i = 0; i < MEMORY_SIZE; ++i) {
            
            cout << "mem[" << i << "]=" << memory[i];
            if (memory[i] < 10 && memory[i] >= 0) { 
                cout << "  "; 
            } else if (memory[i] < 100 && memory[i] >= 10) {
                 cout << " ";
            } else { 
                 cout << " ";
            }

            if ((i + 1) % 10 == 0) {
                cout << endl;
            }
        }
        cout << endl;
    }
}; 

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Kullanim: " << argv[0] << " <dosya_adi> <secenek>" << endl;
        cerr << "Secenek 0: Sadece calistir." << endl;
        cerr << "Secenek 1: Her komutu ve kayitlari gostererek calistir." << endl;
        cerr << "Secenek 2: Her komutu, kayitlari ve bellegi gostererek calistir." << endl;
        return 1;
    }
    string filename = argv[1];
    string optionStr = argv[2];
    int option;

    bool optionValid = true;
    int tempOption = 0;

    for (size_t i = 0; i < optionStr.length(); i++) {
        char c = optionStr[i];
        if (c >= '0' && c <= '9') {
            tempOption = tempOption * 10 + (c - '0');
        } else {
            optionValid = false;
            break;
        }
    }
    option = tempOption;

    if (!optionValid || (option != 0 && option != 1 && option != 2)) {
        cerr << "HATA: Gecersiz secenek degeri. (0, 1 veya 2 olmalidir)" << endl;
        return 1;
    }

    CPU myCPU(filename, option);
    myCPU.run();

    return 0;
}
