#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/time.h>

#define FIFO_C2S "/tmp/fifo_clnt_to_svr"
#define FIFO_S2C "/tmp/fifo_svr_to_clnt"
#define BUFSZ 4096

static double now_sec(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "사용법: %s <input_file> <mode>\n", argv[0]);
        fprintf(stderr, "mode: count | upper | lower | reverse\n");
        return 1;
    }

    const char *input_path = argv[1];
    const char *mode = argv[2];

    if (strcmp(mode, "count") && strcmp(mode, "upper") && strcmp(mode, "lower") && strcmp(mode, "reverse")) {
        fprintf(stderr, "잘못된 mode: %s\n", mode);
        return 1;
    }

    FILE *fin = fopen(input_path, "r");
    if (!fin) {
        perror("입력 파일 열기 실패");
        return 1;
    }

    int fd_out = open(FIFO_C2S, O_WRONLY);
    if (fd_out < 0) {
        perror("서버 FIFO 열기 실패 (C2S)");
        fclose(fin);
        return 1;
    }

    int fd_in = open(FIFO_S2C, O_RDONLY);
    if (fd_in < 0) {
        perror("서버 FIFO 열기 실패 (S2C)");
        close(fd_out);
        fclose(fin);
        return 1;
    }

    FILE *fout = fdopen(fd_out, "w");
    FILE *fres = fdopen(fd_in, "r");
    if (!fout || !fres) {
        perror("fdopen 실패");
        fclose(fin);
        return 1;
    }

    fprintf(fout, "MODE:%s\n", mode);
    fflush(fout);

    char line[BUFSZ];
    char result[BUFSZ];
    int line_no = 0;
    double start = now_sec();

    while (fgets(line, sizeof(line), fin)) {
        line_no++;
        printf("  %d번째 줄 전송...\n", line_no);
        fprintf(fout, "%s", line);
        fflush(fout);

        if (fgets(result, sizeof(result), fres)) {
            printf("  %d번째 줄 결과 수신: %s", line_no, result);
        } else {
            fprintf(stderr, "서버 응답 읽기 실패\n");
            break;
        }
    }

    fprintf(fout, "END\n");
    fflush(fout);

    double end = now_sec();
    printf("\n=== 처리 통계 ===\n");
    printf("처리 모드: %s\n", mode);
    printf("처리한 줄 수: %d줄\n", line_no);
    printf("소요 시간: %.3f초\n", end - start);

    fclose(fin);
    fclose(fout);
    fclose(fres);
    return 0;
}
