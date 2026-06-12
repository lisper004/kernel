#ifndef COMMANDS_H
#define COMMANDS_H

void cmd_ls(char *args);
void cmd_cd(char *args);
void cmd_pwd(void);
void cmd_cat(char *filename);
void cmd_touch(char *filename);
void cmd_mkdir(char *dirname);
void cmd_echo_to_file(char *args);

#endif
