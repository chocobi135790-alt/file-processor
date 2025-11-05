#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#define FIFO_C2S "/tmp/fifo_clnt_to_svr"  // 클라이언트 → 서버
#define FIFO_S2C "/tmp/fifo_svr_to_clnt"  // 서버 → 클라이언트
#define BUFSZ 4096

// 🔹 문자열을 모두 대문자로
static void strtoupper(char *s) {
    for (int i = 0; s[i]; ++i)
        s[i] = (char)toupper((unsigned char)s[i]);
}

// 🔹 문자열을 모두 소문자로
static void strtolower(char *s) {
    for (int i = 0; s[i]; ++i)
        s[i] = (char)tolower((unsigned char)s[i]);
}

// 🔹 문자열을 역순으로
static void strreverse(char *s) {
    size_t n = strlen(s);
    if (n == 0) return;

    int had_nl = 0;
    if (s[n - 1] == '\n') { // 줄 끝 개행 제거
        had_nl = 1;
        s[--n] = '\0';
    }

    for (size_t i = 0, j = n - 1; i < j; ++i, --j) {
        char t = s[i];
        s[i] = s[j];
        s[j] = t;
    }

    if (had_nl) {
        s[n] = '\n';
        s[n + 1] = '\0';
    }
}

// 🔹 단어 수 계산
static int count_words(const char *s) {
    int in_word = 0, words = 0;
    for (int i = 0; s[i]; ++i) {
        if (!isspace((unsigned char)s[i])) {
            if (!in_word) {
                in_word = 1;
                words++;
            }
        } else {
            in_word = 0;
        }
    }
    return words;
}

// 🔹 줄 끝 개행 제외한 문자 수 계산
static int count_chars_no_nl(const char *s) {
    int n = (int)strlen(s);
    if (n > 0 && s[n - 1] == '\n') return n - 1;
    return n;
}

int main(void) {
    // FIFO 생성 (없으면 새로 만듦)
    if (mkfifo(FIFO_C2S, 0666) == -1 && errno != EEXIST) {
        perror("mkfifo C2S");
        return 1;
    }
    if (mkfifo(FIFO_S2C, 0666) == -1 && errno != EEXIST) {
        perror("mkfifo S2C");
        return 1;
    }

    // FIFO 열기
    int fd_in = open(FIFO_C2S, O_RDONLY);
    if (fd_in < 0) {
        perror("open C2S");
        return 1;
    }

    int fd_out = open(FIFO_S2C, O_WRONLY);
    if (fd_out < 0) {
        perror("open S2C");
        close(fd_in);
        return 1;
    }

    FILE *fin = fdopen(fd_in, "r");
    FILE *fout = fdopen(fd_out, "w");
    if (!fin || !fout) {
        perror("fdopen");
        return 1;
    }

    char buf[BUFSZ];
    char mode[16] = "count";
    int line_no = 0;

    // 첫 줄에 클라이언트가 보낸 모드 수신
    if (fgets(buf, sizeof(buf), fin)) {
        if (strncmp(buf, "MODE:", 5) == 0) {
            char *m = buf + 5;
            char *nl = strchr(m, '\n');
            if (nl) *nl = '\0';
            if (!strcmp(m, "count") || !strcmp(m, "upper") || 
                !strcmp(m, "lower") || !strcmp(m, "reverse")) {
                strncpy(mode, m, sizeof(mode) - 1);
                mode[sizeof(mode) - 1] = '\0';
            }
        }
    }

    // 본문 처리
    while (fgets(buf, sizeof(buf), fin)) {
        if (strncmp(buf, "END", 3) == 0)
            break;

        line_no++;
        fprintf(stderr, "%d번째 줄 처리 중...\n", line_no);

        if (!strcmp(mode, "count")) {
            int chars = count_chars_no_nl(buf);
            int words = count_words(buf);
            fprintf(fout, "Line %d: %d chars, %d words\n", line_no, chars, words);
        } else if (!strcmp(mode, "upper")) {
            strtoupper(buf);
            fprintf(fout, "%s", buf);
        } else if (!strcmp(mode, "lower")) {
            strtolower(buf);
            fprintf(fout, "%s", buf);
        } else if (!strcmp(mode, "reverse")) {
            strreverse(buf);
            fprintf(fout, "%s", buf);
        }
        fflush(fout);
    }

    fclose(fin);
    fclose(fout);
    return 0;
}
