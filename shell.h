#ifndef SHELL_H
#define SHELL_H

void shell_init(void);
void shell_process_command(char *cmd);
void shell_handle_char(char c);
void shell_timer_tick(void);

#endif
