
#ifndef HELPER_H
#define HELPER_H

#define DASH_BOARD        0x01
#define MENU_FLAG         0x02
#define PASSWORD_SCREEN   0x03
#define VIEW_LOG          0x04
#define CLEAR_LOG          0x05
#define DOWNLOAD_LOG       0x06
#define SET_TIME           0x07
#define CHANGE_PASSWORD    0x08
#define RESET_VIEW_LOG    0X01
#define RESET_PASSWORD 0x13
#define RESET_MENU 0x12
#define RESET_NOTHING 0x00
#define RESET_CLEAR_LOG    0X02
#define RESET_DOWNLOAD_LOG    0X03
#define RESET_CHANGE_PASSWORD    0X04
#define RESET_SET_TIME    0X05

#define RETURN_SUCCESS 0xA0
#define RETURN_BACK  0xA1

void display_dashboard(unsigned char event[], unsigned char speed);
void log_event(unsigned char event[],unsigned char speed);
unsigned char check_password(unsigned char key, unsigned char reset_flag);
unsigned char menu_screen(unsigned char reset_flag, unsigned char key);
void view_log_screen(unsigned char key, unsigned char reset_flag);
void clear_log_screen(unsigned char key);
void download_log_screen(unsigned char key, unsigned char reset_flag);
void change_password_screen(unsigned char key, unsigned char reset_flag);
void set_time_screen(unsigned char key, unsigned char reset_flag);
#endif /* HELPER_H */