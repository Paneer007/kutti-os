#include "include/user/user.h"

void
main(void) {
    while (1) {
    prompt:
        printf("> ");
        char cmdline[128];
        int i = 0;
        for (;;) {
            char ch = getchar();
            if (ch == '\r' || ch == '\n') {
                printf("\n");
                cmdline[i] = '\0';
                break;
            }
            else if (ch == '\b' || ch == 127) {
                /* handle backspace or DEL */
                if (i > 0) {
                    i--;
                    /* erase character on screen */
                    printf("\b \b");
                }
                /* else nothing to delete */
                continue;
            }
            else {
                /* regular character */
                if (i == sizeof(cmdline) - 1) {
                    printf("\ncommand line too long\n");
                    goto prompt;
                }
                putchar(ch);
                cmdline[i++] = ch;
            }
        }

        if (strcmp(cmdline, "hello") == 0)
            printf("Hello world from shell!\n");
        else if (strcmp(cmdline, "exit") == 0)
            exit();
        else if (strcmp(cmdline, "readfile") == 0) {
            char buf[128];
            int len = readfile("hello.txt", buf, sizeof(buf));
            if (len < 0) {
                printf("readfile error\n");
            } else {
                buf[len] = '\0';
                printf("%s\n", buf);
            }
        }
        else if (strcmp(cmdline, "writefile") == 0)
            writefile("hello.txt", "Hello from shell!\n", 19);
        else
            printf("unknown command: %s\n", cmdline);
    }
}