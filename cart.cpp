#include "cart.h"
#include "rom_data_raw.h"
//#include "LittleFS.h"

#define pool_size           0x20000
#define pool_size_moc       0x60000
#define pool_size_half      0x10000

DMAMEM u8 rom1[pool_size] = {0};  
//DMAMEM u8 rom2[pool_size] = {0};
//DMAMEM u8 rom3[pool_size] = {0};

typedef struct {
    char filename[1024];
    u32 rom_size;
    //u8 *rom_data;
    u8 *rom_data_pool[4];      
    rom_header *header;

    //mbc1 related data
    bool ram_enabled;
    bool ram_banking;

    u8 *rom_bank_x;
    u8 banking_mode;

    u8 rom_bank_value;
    u8 ram_bank_value;

    u8 *ram_bank; //current selected ram bank
    u8 *ram_banks[16]; //all ram banks

    //for battery
    bool battery; //has battery
    bool need_save; //should save battery backup.
} cart_context;

static cart_context ctx;

/*
u8* get_rom_data(uint8_t i){
  return ctx.rom_data_pool[i];
}
*/

bool cart_need_save() {
    return ctx.need_save;
}

bool cart_mbc1() {
    return BETWEEN(ctx.header->type, 1, 3);
}

bool cart_battery() {
    //mbc1 only for now...
    return ctx.header->type == 3;
}

static const char* ROM_TYPES[] = {
    "ROM ONLY",
    "MBC1",
    "MBC1+RAM",
    "MBC1+RAM+BATTERY",
    "0x04 ???",
    "MBC2",
    "MBC2+BATTERY",
    "0x07 ???",
    "ROM+RAM 1",
    "ROM+RAM+BATTERY 1",
    "0x0A ???",
    "MMM01",
    "MMM01+RAM",
    "MMM01+RAM+BATTERY",
    "0x0E ???",
    "MBC3+TIMER+BATTERY",
    "MBC3+TIMER+RAM+BATTERY 2",
    "MBC3",
    "MBC3+RAM 2",
    "MBC3+RAM+BATTERY 2",
    "0x14 ???",
    "0x15 ???",
    "0x16 ???",
    "0x17 ???",
    "0x18 ???",
    "MBC5",
    "MBC5+RAM",
    "MBC5+RAM+BATTERY",
    "MBC5+RUMBLE",
    "MBC5+RUMBLE+RAM",
    "MBC5+RUMBLE+RAM+BATTERY",
    "0x1F ???",
    "MBC6",
    "0x21 ???",
    "MBC7+SENSOR+RUMBLE+RAM+BATTERY",
};


static const char* LIC_CODE[0xA5] = {
[0x00] = "None",
[0x01] = "Nintendo R&D1",
[0x02] = "UNKNOWN",
[0x03] = "UNKNOWN",
[0x04] = "UNKNOWN",
[0x05] = "UNKNOWN",
[0x06] = "UNKNOWN",
[0x07] = "UNKNOWN",
[0x08] = "Capcom",
[0x09] = "UNKNOWN",
[0x0a] = "UNKNOWN",
[0x0b] = "UNKNOWN",
[0x0c] = "UNKNOWN",
[0x0d] = "UNKNOWN",
[0x0e] = "UNKNOWN",
[0x0f] = "UNKNOWN",
[0x10] = "UNKNOWN",
[0x11] = "UNKNOWN",
[0x12] = "UNKNOWN",
[0x13] = "Electronic Arts",
[0x14] = "UNKNOWN",
[0x15] = "UNKNOWN",
[0x16] = "UNKNOWN",
[0x17] = "UNKNOWN",
[0x18] = "Hudson Soft",
[0x19] = "b-ai",
[0x1a] = "UNKNOWN",
[0x1b] = "UNKNOWN",
[0x1c] = "UNKNOWN",
[0x1d] = "UNKNOWN",
[0x1e] = "UNKNOWN",
[0x1f] = "UNKNOWN",
[0x20] = "kss",
[0x21] = "UNKNOWN",
[0x22] = "pow",
[0x23] = "UNKNOWN",
[0x24] = "PCM Complete",
[0x25] = "san-x",
[0x26] = "UNKNOWN",
[0x27] = "UNKNOWN",
[0x28] = "Kemco Japan",
[0x29] = "seta",
[0x2a] = "UNKNOWN",
[0x2b] = "UNKNOWN",
[0x2c] = "UNKNOWN",
[0x2d] = "UNKNOWN",
[0x2e] = "UNKNOWN",
[0x2f] = "UNKNOWN",
[0x30] = "Viacom",
[0x31] = "Nintendo",
[0x32] = "Bandai",
[0x33] = "Ocean/Acclaim",
[0x34] = "Konami",
[0x35] = "Hector",
[0x36] = "UNKNOWN",
[0x37] = "Taito",
[0x38] = "Hudson",
[0x39] = "Banpresto",
[0x3a] = "UNKNOWN",
[0x3b] = "UNKNOWN",
[0x3c] = "UNKNOWN",
[0x3d] = "UNKNOWN",
[0x3e] = "UNKNOWN",
[0x3f] = "UNKNOWN",
[0x40] = "UNKNOWN",
[0x41] = "Ubi Soft",
[0x42] = "Atlus",
[0x43] = "UNKNOWN",
[0x44] = "Malibu",
[0x45] = "UNKNOWN",
[0x46] = "angel",
[0x47] = "Bullet-Proof",
[0x48] = "UNKNOWN",
[0x49] = "irem",
[0x4a] = "UNKNOWN",
[0x4b] = "UNKNOWN",
[0x4c] = "UNKNOWN",
[0x4d] = "UNKNOWN",
[0x4e] = "UNKNOWN",
[0x4f] = "UNKNOWN",
[0x50] = "Absolute",
[0x51] = "Acclaim",
[0x52] = "Activision",
[0x53] = "American sammy",
[0x54] = "Konami",
[0x55] = "Hi tech entertainment",
[0x56] = "LJN",
[0x57] = "Matchbox",
[0x58] = "Mattel",
[0x59] = "Milton Bradley",
[0x5a] = "UNKNOWN",
[0x5b] = "UNKNOWN",
[0x5c] = "UNKNOWN",
[0x5d] = "UNKNOWN",
[0x5e] = "UNKNOWN",
[0x5f] = "UNKNOWN",
[0x60] = "Titus",
[0x61] = "Virgin",
[0x62] = "UNKNOWN",
[0x63] = "UNKNOWN",
[0x64] = "LucasArts",
[0x65] = "UNKNOWN",
[0x66] = "UNKNOWN",
[0x67] = "Ocean",
[0x68] = "UNKNOWN",
[0x69] = "Electronic Arts",
[0x6a] = "UNKNOWN",
[0x6b] = "UNKNOWN",
[0x6c] = "UNKNOWN",
[0x6d] = "UNKNOWN",
[0x6e] = "UNKNOWN",
[0x6f] = "UNKNOWN",
[0x70] = "Infogrames",
[0x71] = "Interplay",
[0x72] = "Broderbund",
[0x73] = "sculptured",
[0x74] = "UNKNOWN",
[0x75] = "sci",
[0x76] = "UNKNOWN",
[0x77] = "UNKNOWN",
[0x78] = "THQ",
[0x79] = "Accolade",
[0x7a] = "UNKNOWN",
[0x7b] = "UNKNOWN",
[0x7c] = "UNKNOWN",
[0x7d] = "UNKNOWN",
[0x7e] = "UNKNOWN",
[0x7f] = "UNKNOWN",
[0x80] = "misawa",
[0x81] = "UNKNOWN",
[0x82] = "UNKNOWN",
[0x83] = "lozc",
[0x84] = "UNKNOWN",
[0x85] = "UNKNOWN",
[0x86] = "Tokuma Shoten Intermedia",
[0x87] = "Tsukuda Original",
[0x88] = "UNKNOWN",
[0x89] = "UNKNOWN",
[0x8a] = "UNKNOWN",
[0x8b] = "UNKNOWN",
[0x8c] = "UNKNOWN",
[0x8d] = "UNKNOWN",
[0x8e] = "UNKNOWN",
[0x8f] = "UNKNOWN",
[0x90] = "UNKNOWN",
[0x91] = "Chunsoft",
[0x92] = "Video system",
[0x93] = "Ocean/Acclaim",
[0x94] = "UNKNOWN",
[0x95] = "Varie",
[0x96] = "Yonezawa/s’pal",
[0x97] = "Kaneko",
[0x98] = "UNKNOWN",
[0x99] = "Pack in soft",
[0x9a] = "UNKNOWN",
[0x9b] = "UNKNOWN",
[0x9c] = "UNKNOWN",
[0x9d] = "UNKNOWN",
[0x9e] = "UNKNOWN",
[0x9f] = "UNKNOWN",
[0xa0] = "UNKNOWN",
[0xa1] = "UNKNOWN",
[0xa2] = "UNKNOWN",
[0xa3] = "UNKNOWN",
[0xa4] = "Konami (Yu-Gi-Oh!)"  
};

const char* cart_lic_name() {
    if (ctx.header->new_lic_code <= 0xA4) {
        return LIC_CODE[ctx.header->lic_code];
    }
    return "UNKNOWN";
}

const char* cart_type_name() {
    if (ctx.header->type <= 0x22) {
        return ROM_TYPES[ctx.header->type];
    }
    return "UNKNOWN";
}

bool cart_setup_banking() {
    for (int i=0; i<16; i++) {
        ctx.ram_banks[i] = 0;

        if ((ctx.header->ram_size == 2 && i == 0) ||
            (ctx.header->ram_size == 3 && i < 4) || 
            (ctx.header->ram_size == 4 && i < 16) || 
            (ctx.header->ram_size == 5 && i < 8)) {
            ctx.ram_banks[i] = (u8*)malloc(0x2000 * sizeof(uint8_t));
            if(!ctx.ram_banks[i]) return false;
            memset(ctx.ram_banks[i], 0, 0x2000);
        }
    }

    ctx.ram_bank = ctx.ram_banks[0];
    //ctx.rom_bank_x = ctx.rom_data + 0x4000; //rom bank 1
    ctx.rom_bank_x = ctx.rom_data_pool[0] + 0x4000; //rom bank 1
    return true;
}

int8_t cart_load(const char *cart, char* buff, uint32_t *sum) {

    snprintf(ctx.filename, sizeof(ctx.filename), "%s", cart);

    
    
    /*if(!LittleFS.begin()){      
      return 0;
    }

    File rom_file = LittleFS.open("/Super Mario Land.gb");
    
    if(!rom_file){   
      return -1;
    }

    uint32_t velikost_rom = rom_file.size();
    */
    
    
    
    /*uint8_t n = velikost_rom / 0x8000;      TOTO JE PRO ESP32
    if(n > 9) return -2;
  
    uint8_t zbytek = velikost_rom % 0x8000;
    
    if(n < 1){
      ctx.rom_data_pool[0] = (uint8_t*)malloc(velikost_rom * sizeof(uint8_t));        
      rom_file.read(ctx.rom_data_pool[0], velikost_rom);
    }else{
      for(uint8_t i = 0; i < n; i++){
        ctx.rom_data_pool[i] = (uint8_t*)malloc(0x8000 * sizeof(uint8_t));        
        if(!ctx.rom_data_pool[i]) return -3;        
        rom_file.read(ctx.rom_data_pool[i], 0x8000);
      }
        if(zbytek > 0){
          ctx.rom_data_pool[n] = (uint8_t*)malloc(zbytek * sizeof(uint8_t));
          if(!ctx.rom_data_pool[n]) return -4;        
          rom_file.read(ctx.rom_data_pool[n], zbytek);  
        }        
    }*/

    
   uint32_t velikost_cartrige = sizeof(cartrige_00) / sizeof(cartrige_00[0]);
   uint8_t podil =  velikost_cartrige / pool_size; //131 072B taky potreba pool_size * 3
   uint32_t zbytek = velikost_cartrige % pool_size;

   ctx.rom_data_pool[0] = NULL;
   ctx.rom_data_pool[1] = NULL;    
   ctx.rom_data_pool[2] = NULL;
   ctx.rom_data_pool[3] = NULL;
   const uint32_t offset_2 = pool_size * 2;
 
   /*sprintf(buff,"sizeof(cartrige_00) = %u\n &cartrige_00 = %p\n sizeof(cartrige_01) = %u\n &cartrige_01 = %p\n sizeof(rom1) = %u\n &rom1 = %p\n",
          (unsigned)sizeof(cartrige_00), (void*)cartrige_00, (unsigned)sizeof(cartrige_01), (void*)cartrige_01, (unsigned)sizeof(rom1), (void*)rom1);
    */

    sprintf(buff, "podil: %d zbytek: %d", podil, zbytek);
    
/*
   if(podil == 4){
    for(uint32_t i = 0; i < pool_size; i++){
      rom1[i] = pgm_read_byte(&cartrige_00[i]);      
    }
    ctx.rom_data_pool[0] = rom1;

    for(uint32_t i = 0; i < pool_size; i++){
      rom2[i] = pgm_read_byte(&cartrige_00[pool_size + i]);      
    }
    ctx.rom_data_pool[1] = rom2;

    for(uint32_t i = 0; i < pool_size; i++){
      rom3[i] = pgm_read_byte(&cartrige_00[offset_2 + i]);      
    }
    ctx.rom_data_pool[2] = rom3;
    
    ctx.rom_data_pool[3] = (uint8_t*)malloc(pool_size * sizeof(uint8_t));      
      for(uint32_t i = 0; i < pool_size; i++){
        ctx.rom_data_pool[3][i] = pgm_read_byte(&cartrige_00[pool_size_moc + i]);
      }
   }else if(podil == 3){
      return -7;
   }
   */

   if(podil < 1){    
     for(uint32_t i = 0; i < velikost_cartrige; i++){
      rom1[i] = pgm_read_byte(&cartrige_00[i]);      
     }   
     ctx.rom_data_pool[0] = rom1;
      
  }else if(podil < 2){    
    for(uint32_t i = 0; i < pool_size ; i++){
      rom1[i] = pgm_read_byte(&cartrige_00[i]);
    } 
    
    ctx.rom_data_pool[0] = rom1;
    
    if(zbytek > 0){
      ctx.rom_data_pool[1] = (uint8_t*)malloc(zbytek * sizeof(uint8_t));      
      for(uint32_t i = 0; i < zbytek; i++){
        ctx.rom_data_pool[1][i] = pgm_read_byte(&cartrige_00[pool_size + i]);
      }      
    }
    
  }else if(podil < 3){    
    for(uint32_t i = 0; i < pool_size; i++){
      rom1[i] = pgm_read_byte(&cartrige_00[i]);
    }
    ctx.rom_data_pool[0] = rom1;
   
    ctx.rom_data_pool[1] = (uint8_t*)malloc(pool_size * sizeof(uint8_t));
    
    for(uint32_t i = 0; i < pool_size; i++){
      ctx.rom_data_pool[1][i] = pgm_read_byte(&cartrige_00[pool_size + i]);
    }

    if(zbytek > 0){
      ctx.rom_data_pool[2] = (uint8_t*)malloc(zbytek * sizeof(uint8_t));      
      for(uint32_t i = 0; i < zbytek; i++){
        ctx.rom_data_pool[2][i] = pgm_read_byte(&cartrige_00[offset_2 + i]);
      }
    }   
   }
   else strcat(buff, "rom moc velka");//sprintf(buff, "ROM MOC VELKA"); 
    

    ctx.header = (rom_header *)(ctx.rom_data_pool[0] + 0x100); // spolecne pro esp a teensy
    
    ctx.header->title[15] = 0;
    ctx.battery = cart_battery();
    ctx.need_save = false;

    if(!cart_setup_banking()) return -5;
    
    u16 x = 0;
    for (u16 i=0x0134; i<=0x014C; i++) {
        //x = x - ctx.rom_data[i] - 1;
        x = x - ctx.rom_data_pool[0][i] - 1;
    }

    if(ctx.battery) {
       cart_battery_load();
    }
    return 1;
}


void cart_battery_load() {
    if (!ctx.ram_bank) {
        return;
    }
    /*
    char fn[1048];
    sprintf(fn, "/%s.battery", ctx.filename);
    const char* f = fn;
   
    File load_file = LittleFS.open(f, FILE_READ, true);
    if(!load_file){
      //Serial.println("Failed to open file for load");
      return;
    }
    load_file.read(ctx.ram_bank, 0x2000);
    load_file.close();
  
    return;  */  
}

void cart_battery_save() {
    if (!ctx.ram_bank) {
        return;
    }
    /*char fn[1048];
    sprintf(fn, "/%s.battery", ctx.filename);
    const char* f = fn;
   
    File save_file = LittleFS.open(f, FILE_WRITE, true);
    if(!save_file){
      //Serial.println("Failed to open file for load");
      return;
    }
    //const uint8_t* ptr = (const uint8_t*)cart_get_context()->ram_bank;
    save_file.write(ctx.ram_bank, 0x2000);
    save_file.close();
  
    return;    */
}


u8 cart_read(u16 address) {
    if (!cart_mbc1() || address < 0x4000) {
        //return ctx.rom_data[address];        
        return ctx.rom_data_pool[0][address];        
    }

    if ((address & 0xE000) == 0xA000) {
        if (!ctx.ram_enabled) {
            return 0xFF;
        }

        if (!ctx.ram_bank) {
            return 0xFF;
        }
        return ctx.ram_bank[address - 0xA000];        
    }    
    return ctx.rom_bank_x[address - 0x4000];
}

void cart_write(u16 address, u8 value) {
    if (!cart_mbc1()) {
        return;
    }

    if (address < 0x2000) {
        ctx.ram_enabled = ((value & 0xF) == 0xA);
    }

    if ((address & 0xE000) == 0x2000) {
        //rom bank number
        if (value == 0) {
            value = 1;
        }

        value &= 0b11111;

        ctx.rom_bank_value = value;
        //ctx.rom_bank_x = ctx.rom_data + (0x4000 * ctx.rom_bank_value);
        
        
        //TOTO JE PRO ESP32
                
        u32 rom_offset = 0x4000 * ctx.rom_bank_value;        
        u8 rom_pool_index = rom_offset / 0x20000;
        u32 zbytek = rom_offset % 0x20000;        
        ctx.rom_bank_x = ctx.rom_data_pool[rom_pool_index] + zbytek;    
    }

    if ((address & 0xE000) == 0x4000) {
        //ram bank number
        ctx.ram_bank_value = value & 0b11;

        if (ctx.ram_banking) {
            if (cart_need_save()) {
                cart_battery_save();
            }

            ctx.ram_bank = ctx.ram_banks[ctx.ram_bank_value];
        }
    }

    if ((address & 0xE000) == 0x6000) {
        //banking mode select
        ctx.banking_mode = value & 1;

        ctx.ram_banking = ctx.banking_mode;

        if (ctx.ram_banking) {
            if (cart_need_save()) {
                cart_battery_save();
            }
            
            ctx.ram_bank = ctx.ram_banks[ctx.ram_bank_value];
        }
    }

    if ((address & 0xE000) == 0xA000) {
        if (!ctx.ram_enabled) {
            return;
        }

        if (!ctx.ram_bank) {
            return;
        }

        ctx.ram_bank[address - 0xA000] = value;

        if (ctx.battery) {
            ctx.need_save = true;
        }
    }
}

void safe_copy_from_progmem(uint8_t *dst, const uint8_t *src, uint32_t len){
  const uint32_t CHUNK = 4096;           // 4 KB safe chunk size
  uint32_t pos = 0;
  while (pos < len) {
    uint32_t n = len - pos;
    if (n > CHUNK) n = CHUNK;
    for (uint32_t i = 0; i < n; i++) {
      dst[pos + i] = pgm_read_byte(src + pos + i);
    }
    pos += n;
    yield();                             // let USB/RTOS breathe
  }
}
