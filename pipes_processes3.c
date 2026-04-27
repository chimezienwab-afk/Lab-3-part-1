#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

// HELPER FUNCTION: Reduces duplicated code for closing pipes
void close_all_pipes(int pipe1[2], int pipe2[2]) {
    close(pipe1[0]);
    close(pipe1[1]);
    close(pipe2[0]);
    close(pipe2[1]);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <search_term>\n", argv[0]);
        exit(EXIT_FAILURE); // Explicitly use exit() for robustness
    }

    int pipe1[2];
    if (pipe(pipe1) == -1) {
        perror("Error creating pipe 1");
        exit(EXIT_FAILURE);
    }

    pid_t pid1 = fork();

    if (pid1 < 0) {
        perror("Error forking P2");
        exit(EXIT_FAILURE);
    }

    // ----------------------------------------
    // P2 (Child Process) and P3 (Grandchild)
    // ----------------------------------------
    if (pid1 == 0) {
        int pipe2[2];
        if (pipe(pipe2) == -1) {
            perror("Error creating pipe 2");
            exit(EXIT_FAILURE);
        }

        pid_t pid2 = fork();

        if (pid2 < 0) {
            perror("Error forking P3");
            exit(EXIT_FAILURE);
        }

        // ----------------------------------------
        // P3 (Child's Child / Grandchild Process - executes 'sort')
        // ----------------------------------------
        if (pid2 == 0) {
            dup2(pipe2[0], 0);

            // Use the new helper function
            close_all_pipes(pipe1, pipe2);

            char *sort_args[] = {"sort", NULL};
            execvp("sort", sort_args);
            
            perror("Error executing sort");
            exit(EXIT_FAILURE);
        } 
        
        // ----------------------------------------
        // P2 (Child Process - executes 'grep')
        // ----------------------------------------
        else {
            dup2(pipe1[0], 0);
            dup2(pipe2[1], 1);

            // Use the new helper function
            close_all_pipes(pipe1, pipe2);

            char *grep_args[] = {"grep", argv[1], NULL};
            execvp("grep", grep_args);
            
            perror("Error executing grep");
            exit(EXIT_FAILURE);
        }
    } 
    
    // ----------------------------------------
    // P1 (Parent Process - executes 'cat')
    // ----------------------------------------
    else {
        dup2(pipe1[1], 1);

        // Parent only knows about pipe 1
        close(pipe1[0]);
        close(pipe1[1]);

        char *cat_args[] = {"cat", "scores", NULL};
        execvp("cat", cat_args);
        
        // If execvp succeeds, this code is never reached.
        // If it fails, we handle the error gracefully by reaping children first.
        perror("Error executing cat");
        
        // Wait for children so they don't become zombies if the parent crashes
        wait(NULL); 
        wait(NULL); 
        
        exit(EXIT_FAILURE);
    }

    return 0;
}