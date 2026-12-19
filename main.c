#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
char *readfile(const char *path) {
  FILE *f = fopen(path, "rb");
  if (f == NULL) {
    return NULL;
  }
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return NULL;
  }
  long size = ftell(f);
  if (size < 0) {
    fclose(f);
    return NULL;
  }
  rewind(f);
  char *buf = malloc((size_t)size * (sizeof(char)) + 1);
  if (buf == NULL) {
    fclose(f);
    fprintf(stderr, "OOM\n");
    exit(1);
  }
  size_t n = fread(buf, 1, (size_t)size, f);
  if (n != (size_t)size) {
    free(buf);
    return NULL;
  }
  fclose(f);
  buf[size] = '\0';
  return buf;
}

void regurgigate_c(FILE *out, const char *source) {
  fprintf(
      out,
      "#include <stdio.h>\nint main(void){\n unsigned char "
      "tape[30000]={0};\n unsigned char *p=tape;\n"); // apparently gcc doesnt
                                                      // guarantee unsigned :(
  for (const char *s = source; *s != '\0'; s++) {
    switch (*s) {
    case '>':
      fprintf(out, "++p;\n");
      break;
    case '<':
      fprintf(out, "--p;\n");
      break;
    case '+':
      fprintf(out, "++*p;\n");
      break;
    case '-':
      fprintf(out, "--*p;\n");
      break;
    case '.':
      fprintf(out, "putchar(*p);\n");
      break;
    case ',':
      fprintf(out, "*p = getchar();\n");
      break;
    case '[':
      fprintf(out, "while (*p) {\n");
      break;
    case ']':
      fprintf(out, "}\n");
      break;
    default:
      break;
    }
  }
  fprintf(out, "return 0;}\n");
}

int main(int argc, char **argv) {
  if (argc == 1) {
    fprintf(stderr,
            "usage: %s /path/to/source.bf -o /path/to/output/binary\nordering "
            "matters btw\n",
            argv[0]);
    exit(1);
  }
  if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
    printf("usage: %s /path/to/source.bf -o /path/to/output/binary\nordering "
           "matters btw\n",
           argv[0]);
    return 0;
  }
  if (argc != 4) {
    fprintf(stderr,
            "usage: %s /path/to/source.bf -o /path/to/output/binary\nordering "
            "matters btw\n",
            argv[0]);
    exit(1);
  }
  if (strcmp(argv[2], "-o") != 0 &&
      strcmp(argv[2], "--output") !=
          0) { // screw u demorgans law, fucked me up so much
    fprintf(stderr,
            "usage: %s /path/to/source.bf -o /path/to/output/binary\nordering "
            "matters btw\n",
            argv[0]);
    exit(1);
  }
  if (strcmp(argv[1], argv[3]) == 0) {
    fprintf(stderr, "source and destination cannot be the same\n");
    exit(1);
  }
  if (strlen(argv[1]) < 4) {
    fprintf(stderr, "invalid source type.\n");
    exit(1);
  }

  char *extension = &argv[1][strlen(argv[1]) - 3];
  if (strcmp(extension, ".bf") != 0) {
    fprintf(stderr, "invalid source type.\n");
    exit(1);
  }

  size_t out_len = 0;
  char *infile = argv[1];
  char *outfile = argv[3];
  char *source = readfile((const char *)infile);
  if (source == NULL) {
    fprintf(stderr, "error in reading source\n");
    exit(1);
  }
  char tempfile[] = "/tmp/bfcXXXXXX";
  int fd = mkstemp(tempfile);
  if (fd < 0) {
    perror("mkstemp");
    exit(1);
  }
  FILE *out = fdopen(fd, "wb");
  if (out == NULL) {
    close(fd);
    unlink(tempfile);
    perror("fdopen");
    return 1;
  }
  regurgigate_c(out, (const char *)source);
  if (fclose(out) != 0) {
    unlink(tempfile);
    perror("fclose");
    exit(1);
  }
  char cmd[PATH_MAX + 64];
  snprintf(cmd, sizeof cmd, "gcc -x c -O2 -o '%s' '%s'", outfile, tempfile);
  if (system(cmd) != 0) {
    fprintf(stderr,
            "error: gcc failed, ensure you have it installed and configured. "
            "intermediate c file is generated at %s\n",
            tempfile);
    exit(1);
  }
  unlink(tempfile);
  return 0;
}