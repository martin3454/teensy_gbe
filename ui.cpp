#include "ui.h"
//#include "emu.h"
#include "bus.h"
#include "ppu.h"
#include "gamepad.h"

/*pro esp32
 * #include <SPI.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI(); 
*/

#include "SPI.h"
#include "ILI9341_t3.h"
#include "font_Arial.h"

// For the Adafruit shield, these are the default.
#define TFT_DC  9
#define TFT_CS 10
#define TFT_RTS 22

ILI9341_t3 tft = ILI9341_t3(TFT_CS, TFT_DC, TFT_RTS);

void ui_init(){

  /*
   * pro esp32
  SPI.begin(14, 12, 13, 15); toto asi nastavit taky pro teensy
  tft.init();
  tft.setRotation(3);
  tft.fillScreen(TFT_GREENYELLOW);
  *
  */
  delay(2000);
  tft.begin();
  tft.setClock(40000000);
  tft.fillScreen(ILI9341_GREENYELLOW);
  tft.setTextColor(ILI9341_BLACK);
  tft.setRotation(3);
  
}

//static uint16_t video_buff2[144*160];
//static uint16_t tile_colors[4] = {0xFFFF, 0xD69A, 0x7BEF, 0x0000}; 

void display_tile(char *buf, u16 startLocation, u16 tileNum, int16_t x, int16_t y) {

    for (u8 tileY = 0; tileY < 16; tileY += 2) {
        u8 b1 = bus_read(startLocation + (tileNum * 16) + tileY);
        u8 b2 = bus_read(startLocation + (tileNum * 16) + tileY + 1);
     
        //sprintf(buf, "0x%02X%02X\n", b1, b2);
        
        for (int8_t _bit = 7; _bit >= 0; _bit--) {
            u8 hi = !!(b1 & (1 << _bit)) << 1;
            u8 lo = !!(b2 & (1 << _bit));            
            u8 color = hi | lo;

            int16_t _x = x + (7 - _bit);
            int16_t _y = y + (tileY / 2);                       
            
            //tft.fillRect(_x, _y, w, h, barva);         
            //tft.drawPixel(_x + 164, _y, tile_colors[color]);                                     
        }
    }
}


void update_dbg_window(char *buf) {
    int16_t xDraw = 0;
    int16_t yDraw = 0;
    int16_t tileNum = 0;
    uint8_t x, y;
    x = y = 0;
    
    u16 addr = 0x8000;

    //oam ram tiles
    for(uint8_t i = 0; i < 40; i++){
        tileNum = ppu_get_context()->oam_ram[i].tile;
        display_tile(buf, addr, tileNum, xDraw + x, yDraw + y);
        xDraw += 8;
        x++;
        if(i % 10 == 0 && i != 0){
            yDraw += 8;
            xDraw = 0;
            y++;
            x = 0;
        }
    }



    
    //384 tiles, 24 x 16
    /*for (uint8_t y =0 ; y < 24; y++) {
        for (uint8_t x = 0; x < 16; x++) {
            display_tile(buf, addr, tileNum, x + xDraw, y + yDraw);
            xDraw += 8;
            tileNum++;
        }
        yDraw += 8;
        xDraw = 0;
    }*/
}


void ui_update(char *buf) {

   u16 *video_buffer = ppu_get_context()->video_buffer;
   //tft.pushImage(0, 0, 160, 144, video_buffer); //toto je pro esp32

   tft.writeRect(0, 0, 160, 144, video_buffer);
 
   //update_dbg_window(buf);  
}

void ui_on_key(bool down, char key) {
    switch(key) {
        case 'B': gamepad_get_state()->b = down; break;
        case 'A': gamepad_get_state()->a = down; break;
        case '*': gamepad_get_state()->start = down; break;
        case '#': gamepad_get_state()->select = down; break;
        case '2': gamepad_get_state()->up = down; break;
        case '5': gamepad_get_state()->down = down; break;
        case '4': gamepad_get_state()->left = down; break;
        case '6': gamepad_get_state()->right = down; break;
    }
}


void ui_handle_events() {
    //SDL_Event e;
    while (1){
        //TODO SDL_UpdateWindowSurface(sdlWindow);
        //TODO SDL_UpdateWindowSurface(sdlTraceWindow);
        //TODO SDL_UpdateWindowSurface(sdlDebugWindow);

        /*if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE) {
            emu_get_context()->die = true;
        }*/
        
    }
}
