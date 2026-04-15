#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>

using namespace std;

struct Job {
    pid_t pid;
    char cmd[256];
    bool done;
};

int main() {
    char line[256];
    Job jobs[100];
    int jobCount = 0;

    while (true) {
        for (int i = 0; i < jobCount; i++) {
            if (!jobs[i].done) {
                int status;
                pid_t result = waitpid(jobs[i].pid, &status, WNOHANG);
                if (result == jobs[i].pid) {
                    jobs[i].done = true;
                }
            }
        }

        cout << "$ ";
        cin.getline(line, 256);

        if (strlen(line) == 0) {
            continue;
        }

        if (strcmp(line, "exit") == 0) {
            break;
        }

        if (strcmp(line, "myjobs") == 0) {
            for (int i = 0; i < jobCount; i++) {
                cout << "[" << jobs[i].pid << "] " << jobs[i].cmd << " ";
                if (jobs[i].done) {
                    cout << "DONE";
                } else {
                    cout << "RUNING";
                }
                cout << endl;
            }
            continue;
        }

        if (strcmp(line, "cd") == 0) {
            cout << "cd failed" << endl;
            continue;
        }

        if (strcmp(line, "cd ..") == 0) {
            if (chdir("..") != 0) {
                cout << "cd failed" << endl;
            }
            continue;
        }

        if (strcmp(line, "cd .") == 0) {
            continue;
        }

        if (strncmp(line, "cd ", 3) == 0) {
            char path[256];
            strcpy(path, line + 3);
            if (chdir(path) != 0) {
                cout << "cd failed" << endl;
            }
            continue;
        }

        char original[256];
        strcpy(original, line);

        bool background = false;
        int len = strlen(line);

        while (len > 0 && line[len - 1] == ' ') {
            line[len - 1] = '\0';
            len--;
        }

        if (len > 0 && line[len - 1] == '&') {
            background = true;
            line[len - 1] = '\0';
            len--;

            while (len > 0 && line[len - 1] == ' ') {
                line[len - 1] = '\0';
                len--;
            }
        }

        char* args[100];
        int count = 0;

        char* token = strtok(line, " ");
        while (token != NULL) {
            args[count] = token;
            count++;
            token = strtok(NULL, " ");
        }
        args[count] = NULL;

        if (args[0] == NULL) {
            continue;
        }

        pid_t pid = fork();

        if (pid < 0) {
            cout << "fork failed" << endl;
            continue;
        }

        if (pid == 0) {
            if (strchr(args[0], '/') != NULL) {
                execv(args[0], args);
                cout << "command not found" << endl;
                exit(1);
            } else {
                char* pathEnv = getenv("PATH");

                if (pathEnv == NULL) {
                    cout << "command not found" << endl;
                    exit(1);
                }

                char pathCopy[2048];
                strcpy(pathCopy, pathEnv);

                char* dir = strtok(pathCopy, ":");

                while (dir != NULL) {
                    char fullPath[512];
                    strcpy(fullPath, dir);
                    strcat(fullPath, "/");
                    strcat(fullPath, args[0]);

                    execv(fullPath, args);

                    dir = strtok(NULL, ":");
                }

                cout << "command not found" << endl;
                exit(1);
            }
        } else {
            if (background) {
                jobs[jobCount].pid = pid;
                strcpy(jobs[jobCount].cmd, original);
                jobs[jobCount].done = false;
                jobCount++;
            } else {
                waitpid(pid, NULL, 0);
            }
        }
    }

    return 0;
}
