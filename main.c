#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <SDL2/SDL.h>

typedef struct{
    uint8_t V[16];
    uint16_t pc;
    uint16_t i;
    uint8_t delay_timer;
    uint8_t sound_timer;
    uint8_t sp;

} CPU;

typedef struct{
    uint8_t ram[4096];
    uint16_t stack[16];
    CPU cpu;
    uint8_t display[32][64];
    bool keypad[16];
    bool draw_flag;

} Chip8;

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
// Place this standard array at the top of your file
uint8_t chip8_fontset[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

bool loadRom(Chip8 *machine, const char *filename){

    FILE *rom = fopen(filename, "rb");
    if (rom == NULL) {
        printf("Error: Could not open ROM file '%s'\n", filename);
        return false;
    }

    //available space
    size_t max_allowed_size = 4096 - 0x200;

    size_t bytes_read = fread(&machine->ram[0x200], sizeof(uint8_t), max_allowed_size, rom);

    if (bytes_read == 0) {
        printf("Error: ROM file is empty or unreadable.\n");
        fclose(rom);
        return false;
    }

    printf("Successfully loaded %zu bytes of '%s' into RAM at 0x200.\n", bytes_read, filename);

    // 4. Clean up file stream resources
    fclose(rom);
    return true;
}

uint16_t fetchInstr(Chip8 *machine,uint16_t pc){
    return ( machine->ram[pc] << 8 ) | machine->ram[pc+1]; //instruction register
    
}

void addOperation(Chip8 *machine, uint8_t x, uint8_t y){
    uint16_t sum = machine->cpu.V[x] + machine->cpu.V[y];
    machine->cpu.V[x] = sum & 0xFF;
    machine->cpu.V[0xF] = (sum > 0xFF);
}

void decodeAndExecute(Chip8 *machine, uint16_t instruction){
    uint8_t instruction_type = instruction>>12;
    uint8_t register_indexX = (instruction>>8) & 0x0F; // bit masking pana 1111 and panra values matum extract agum, so first nibble 0 ayirum
    uint8_t kk = instruction & 0x00FF;
    uint16_t nnn = instruction & 0x0FFF;
    uint8_t register_indexY= (instruction>>4) & 0x0F;
    switch(instruction_type){
        case 0x0:{
            if(register_indexX == 0){
                if((instruction & 0x0F) == 0xE){
                    if (machine->cpu.sp > 0)
                        machine->cpu.pc = machine->stack[--machine->cpu.sp];
                }
                if((instruction & 0x0F) == 0x0){
                    for (int y = 0; y < 32; y++)
                        for (int x = 0; x < 64; x++)
                            machine->display[y][x] = 0;
                }
            }
            else{
                machine->cpu.pc = nnn;
            }
            
            break;
        }
        case 0x1:{
            machine->cpu.pc= nnn;
            
            break;
        }
        case 0x2:{
            if (machine->cpu.sp < 16)
                machine->stack[machine->cpu.sp++] = machine->cpu.pc;
            machine->cpu.pc = nnn;
            break;
        }
        case 0x3:{
            if(machine->cpu.V[register_indexX] == kk){
                machine->cpu.pc+=2;
                
            }
            break;
        }
        case 0x4:{
            if(machine->cpu.V[register_indexX] != kk){
                machine->cpu.pc+=2;
                
            }
            break;
        }
        case 0x5:{
            if(machine->cpu.V[register_indexX] == machine->cpu.V[register_indexY]){
                machine->cpu.pc+=2;
                
            }
            break;
        }
        //6xkk - LD Vx, byte
        case 0x6:{
            
            machine->cpu.V[register_indexX]= kk;
            break;
        }
        //7xkk - ADD Vx, byte
        case 0x7:{
            uint8_t register_indexX = (instruction>>8) & 0x0F;
            uint8_t kk = instruction & 0x00FF;
            machine->cpu.V[register_indexX] += kk;
            break;
        }
        case 0x8:{
            uint8_t registerX= (instruction>>8) & 0x0F;
            uint8_t registerY= (instruction>>4) & 0x0F;
            uint8_t operation_type = instruction & 0x0F;
            switch (operation_type){
                case 0: {
                    machine->cpu.V[registerX] = machine->cpu.V[registerY] ;
                    break;
                }
                case 1: {
                    machine->cpu.V[registerX] |= machine->cpu.V[registerY] ;
                    break;
                }
                case 2: {
                    machine->cpu.V[registerX] &= machine->cpu.V[registerY] ;
                    break;
                }
                case 3: {
                    machine->cpu.V[registerX] ^= machine->cpu.V[registerY] ;
                    break;
                }
                case 4: {
                    addOperation(machine, registerX,registerY);
                    break;
                }
                case 5: {
                    uint8_t flag = (machine->cpu.V[registerX] >= machine->cpu.V[registerY]) ? 1 : 0;
                    machine->cpu.V[registerX] -= machine->cpu.V[registerY] ;
                    machine->cpu.V[0xF] = flag;
                    break;
                }
                case 6: {
                    uint8_t flag = machine->cpu.V[registerX] & 0x01;
                    machine->cpu.V[registerX]>>=1;
                    machine->cpu.V[0xF] = flag;
                    break;
                }
                case 7: {
                    uint8_t flag = (machine->cpu.V[registerY] >= machine->cpu.V[registerX]) ? 1 : 0;
                    machine->cpu.V[registerX] = machine->cpu.V[registerY] - machine->cpu.V[registerX] ;
                    machine->cpu.V[0xF] = flag;
                    break;
                }
                case 0xE: {
                    uint8_t flag = machine->cpu.V[registerX]>>7 & 0x01; // bt masking epaiyum panu to avoid the upper bits interfering
                    machine->cpu.V[registerX]<<=1;
                    machine->cpu.V[0xF] = flag;
                    break;
                }
                default:{
                    printf("unknown operation type: 0x%04X \n",operation_type);
                    break;
                }
            }
            break;
        }
        case 0x9:{
            uint8_t registerX= (instruction>>8) & 0x0F;
            uint8_t registerY= (instruction>>4) & 0x0F;
            
            if (((instruction & 0x000F) == 0) && (machine->cpu.V[registerX] != machine->cpu.V[registerY])){
                machine->cpu.pc+=2;
                
            }
            break;
        }
        case 0xA:{
            machine->cpu.i = nnn;
            break;
        }
        case 0xB:{
            machine->cpu.pc = (nnn) + machine->cpu.V[0];
            
            break;
        }
        case 0xC:{
            machine->cpu.V[register_indexX] = (rand() % 256) & kk;
            break;
        }
        case 0xD:{
            uint8_t n = instruction & 0xF;
            uint16_t I = machine->cpu.i;

            machine->cpu.V[0xF] = 0;

            for (int row = 0; row < n; row++) {
                uint8_t sprite_byte = machine->ram[I + row];

                for (int bit = 0; bit < 8; bit++) {

                    uint8_t msb = (sprite_byte >> 7) & 0x1;
                    sprite_byte <<= 1;

                    uint8_t x = (machine->cpu.V[register_indexX] + bit) & 63;
                    uint8_t y = (machine->cpu.V[register_indexY] + row) & 31;

                    if (msb) {
                        if (machine->display[y][x] == 1)
                            machine->cpu.V[0xF] = 1;

                        machine->display[y][x] ^= 1;
                    }
                }
            }
            machine->draw_flag = true;
            break;
        }
        case 0xE:{
            if ((instruction & 0x0F) == 0xE){
                if (machine->keypad[machine->cpu.V[register_indexX]]){
                    machine->cpu.pc+=2;
                    
                }
            }
            if ((instruction & 0x0F) == 0x1){
                if (!(machine->keypad[machine->cpu.V[register_indexX]])){
                    machine->cpu.pc+=2;
                    
                }
            }
            break;
        }
        case 0xF:{
            uint8_t type = instruction & 0xFF;
            switch(type){
                case 0x07:{
                    machine->cpu.V[register_indexX] = machine->cpu.delay_timer;
                    break;
                }
                case 0x0A:{
                    for(int i=0;i<16;i++){
                        if(machine->keypad[i]){
                            machine->cpu.V[register_indexX] = i;
                            machine->keypad[i] = false;
                            return;
                        }
                    }
                    machine->cpu.pc -= 2;
                    break;
                }
                case 0x15:{
                    machine->cpu.delay_timer = machine->cpu.V[register_indexX];
                    break;
                }
                case 0x18:{
                    machine->cpu.sound_timer = machine->cpu.V[register_indexX];
                    break;
                }
                case 0x1E:{
                    uint16_t sum = machine->cpu.i + machine->cpu.V[register_indexX];
                    machine->cpu.V[0xF] = (sum > 0xFFF);
                    machine->cpu.i = sum & 0xFFF;
                    break;
                }
                case 0x29:{
                    machine->cpu.i = machine->cpu.V[register_indexX] * 5; //font starts at 0x000 , each sprite is 5 bytes long, i sprite addr point panum
                    break;
                }
                case 0x33:{
                    uint8_t value = machine->cpu.V[register_indexX];
                    machine->ram[machine->cpu.i + 0] = value / 100;
                    machine->ram[machine->cpu.i + 1] = (value / 10) % 10;
                    machine->ram[machine->cpu.i + 2] = value % 10;

                    break;
                }
                case 0x55:{
                    uint16_t I = machine->cpu.i;
                    for(int i=0;i<=register_indexX;i++){
                        machine->ram[I+i] = machine->cpu.V[i];
                    }
                    break;
                }
                case 0x65:{
                    uint16_t I = machine->cpu.i;
                    for(int i=0;i<=register_indexX;i++){
                        machine->cpu.V[i] = machine->ram[I+i];
                    }
                    break;
                }
            }
            break;
        }
        default:{
            printf("unknown opcde: 0x%04X \n",instruction);
            break;
        }

    }
}
void updateTime(Chip8 *machine, struct timespec *last_timer_update){
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    long elapsed_ms =
        (now.tv_sec - last_timer_update->tv_sec) * 1000 +
        (now.tv_nsec - last_timer_update->tv_nsec) / 1000000;

    if (elapsed_ms >= 16) {
        if (machine->cpu.delay_timer > 0)
            machine->cpu.delay_timer--;

        if (machine->cpu.sound_timer > 0)
            machine->cpu.sound_timer--;

        *last_timer_update = now;
    }
}
void handleInput(Chip8 *m, int *running) {
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT)
            *running = 0;

        if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
            bool pressed = (e.type == SDL_KEYDOWN);

            switch (e.key.keysym.sym) {
                case SDLK_1: m->keypad[0x1] = pressed; break;
                case SDLK_2: m->keypad[0x2] = pressed; break;
                case SDLK_3: m->keypad[0x3] = pressed; break;
                case SDLK_4: m->keypad[0xC] = pressed; break;

                case SDLK_q: m->keypad[0x4] = pressed; break;
                case SDLK_w: m->keypad[0x5] = pressed; break;
                case SDLK_e: m->keypad[0x6] = pressed; break;
                case SDLK_r: m->keypad[0xD] = pressed; break;

                case SDLK_a: m->keypad[0x7] = pressed; break;
                case SDLK_s: m->keypad[0x8] = pressed; break;
                case SDLK_d: m->keypad[0x9] = pressed; break;
                case SDLK_f: m->keypad[0xE] = pressed; break;

                case SDLK_z: m->keypad[0xA] = pressed; break;
                case SDLK_x: m->keypad[0x0] = pressed; break;
                case SDLK_c: m->keypad[0xB] = pressed; break;
                case SDLK_v: m->keypad[0xF] = pressed; break;
            }
        }
    }
}
void render(Chip8 *machine){
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    for(int y = 0; y < 32; y++){
        for(int x = 0; x < 64; x++){
            if(machine->display[y][x]){
                SDL_Rect r;
                r.x = x * 10;
                r.y = y * 10;
                r.w = 10;
                r.h = 10;

                SDL_RenderFillRect(renderer, &r);
            }
        }
    }

    SDL_RenderPresent(renderer);
}

void chip8_init(Chip8 *m)
{
    for(int i = 0; i < 4096; i++) m->ram[i] = 0;
    for(int i = 0; i < 16; i++) m->cpu.V[i] = 0;

    for(int i = 0; i < 32; i++)
        for(int j = 0; j < 64; j++)
            m->display[i][j] = 0;

    m->cpu.i = 0;
    m->cpu.sp = 0;
    m->cpu.delay_timer = 0;
    m->cpu.sound_timer = 0;
    m->cpu.pc = 0x200;
    m->draw_flag = false;
    for(int i = 0; i < 80; i++) {
        m->ram[i] = chip8_fontset[i];
    }
}

int main(){
    printf("Chip-8 emulator\n");

    srand(time(NULL));

    Chip8 machine = {0};
    chip8_init(&machine);
    struct timespec last_timer_update;
    clock_gettime(CLOCK_MONOTONIC, &last_timer_update);

    if (!loadRom(&machine, "Maze.ch8")) {
        return -1;
    }

    // sdl
    SDL_Init(SDL_INIT_VIDEO);

    window = SDL_CreateWindow(
        "CHIP-8",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        640,
        320,
        SDL_WINDOW_SHOWN
    );

    renderer = SDL_CreateRenderer(window, -1, 0);

    int running = 1;
    const int CYCLES_PER_FRAME = 10;

    while (running) {

        handleInput(&machine, &running);

        
        for (int i = 0; i < CYCLES_PER_FRAME; i++) {
            uint16_t instruction = fetchInstr(&machine, machine.cpu.pc);
            uint16_t prev_pc = machine.cpu.pc;

            decodeAndExecute(&machine, instruction);

            if (prev_pc == machine.cpu.pc)
                machine.cpu.pc += 2;
        }

        //maintain 60HZ i.e. 60 instructions in 1 sec
        updateTime(&machine, &last_timer_update);

        //render display pixels in sdl window
        if (machine.draw_flag) {
            render(&machine);
            machine.draw_flag = false;
        }

        SDL_Delay(16);
    }
    //clean sdl
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}