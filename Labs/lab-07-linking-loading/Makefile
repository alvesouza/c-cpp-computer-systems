# Lab 07 --- linking and loading. GNU make; outputs go to build/.
#   Linux/WSL2:  make all inspect puzzle interpose ; make bind (Linux only) ; make interpose-rt (Linux only)
#   Windows:     mingw32-make all inspect puzzle interpose   (MSYS2 mingw64/bin first on PATH)
CC      := gcc
CFLAGS  := -std=c17 -O2 -Wall -Wextra
# -O0 for Task 5: at -O2 gcc deletes malloc/free pairs whose memory is unused (see README)
IFLAGS  := -std=c17 -O0 -Wall -Wextra
B       := build
N       ?= 5000

ifeq ($(OS),Windows_NT)
  SO  := dll
  EXE := .exe
  # name the DLL itself: with -L$(B) -lvector, ld would pick libvector.a before libvector.dll
  DLINK := $(B)/libvector.dll
else
  SO  := so
  EXE :=
  DLINK := -L$(B) -lvector -Wl,-rpath,'$$ORIGIN'
endif

.PHONY: all inspect puzzle interpose interpose-rt bind clean

# ---- Task 1: one source, two libraries -------------------------------------------------------
all: $(B)/libvector.a $(B)/libvector.$(SO) $(B)/prog_s$(EXE) $(B)/prog_d$(EXE)
	./$(B)/prog_s$(EXE)
	./$(B)/prog_d$(EXE)

$(B):
	mkdir -p $(B)

$(B)/%.o: %.c vector.h | $(B)
	$(CC) $(CFLAGS) -c $< -o $@

$(B)/%.pic.o: %.c vector.h | $(B)
	$(CC) $(CFLAGS) -fPIC -c $< -o $@

$(B)/libvector.a: $(B)/addvec.o $(B)/multvec.o
	ar rcs $@ $^

$(B)/libvector.$(SO): $(B)/addvec.pic.o $(B)/multvec.pic.o
	$(CC) -shared -o $@ $^

$(B)/prog_s$(EXE): $(B)/main2.o $(B)/libvector.a
	$(CC) -o $@ $^

$(B)/prog_d$(EXE): $(B)/main2.o $(B)/libvector.$(SO)
	$(CC) -o $@ $(B)/main2.o $(DLINK)

# ---- Task 2: look inside ---------------------------------------------------------------------
inspect: all
	nm $(B)/main2.o
	objdump -dr $(B)/main2.o
	ar t $(B)/libvector.a
	nm $(B)/prog_s$(EXE) | grep -E ' (addvec|multvec|addcnt|multcnt)$$' || true
ifeq ($(OS),Windows_NT)
	objdump -p $(B)/prog_d$(EXE) | grep -E 'DLL Name|addvec|addcnt' || true
	objdump -d --disassemble=addvec $(B)/prog_d$(EXE) | grep -A2 '<addvec>:'
else
	readelf -d $(B)/prog_d | grep -E 'NEEDED|RUNPATH|FLAGS' || true
	objdump -R $(B)/prog_d | grep -E 'addvec|addcnt' || true
	objdump -d --section=.plt --section=.plt.sec $(B)/prog_d | grep -A3 'addvec' || true
endif

# ---- Task 3: the puzzle (predict first!) -------------------------------------------------------
puzzle: | $(B)
	$(CC) -std=c17 -O0 -c puzzle/extra.c -o $(B)/extra.o && ar rcs $(B)/libextra.a $(B)/extra.o
	-@echo "--- 1: default flags"; $(CC) -std=c17 -O0 -o $(B)/pz1$(EXE) puzzle/main.c puzzle/bump.c puzzle/reset.c && ./$(B)/pz1$(EXE)
	-@echo "--- 2: -fcommon"; $(CC) -std=c17 -O0 -fcommon -o $(B)/pz2$(EXE) puzzle/main.c puzzle/bump.c puzzle/reset.c && ./$(B)/pz2$(EXE)
	-@echo "--- 3: -fcommon + libextra.a"; $(CC) -std=c17 -O0 -fcommon -o $(B)/pz3$(EXE) puzzle/main.c puzzle/bump.c puzzle/reset.c $(B)/libextra.a && ./$(B)/pz3$(EXE)
	-@echo "--- 4: -fcommon -DUSE_EXTRA + libextra.a"; $(CC) -std=c17 -O0 -fcommon -DUSE_EXTRA -o $(B)/pz4$(EXE) puzzle/main.c puzzle/bump.c puzzle/reset.c $(B)/libextra.a && ./$(B)/pz4$(EXE)

# ---- Task 4: lazy vs eager binding (Linux only) -------------------------------------------------
bind: | $(B)
	python3 bind/gen.py $(N) $(B)/bind
	$(CC) -O1 -fPIC -shared -o $(B)/bind/libmany.so $(B)/bind/libmany.c
	for p in call_all call_one; do \
	  $(CC) -O1 -o $(B)/bind/$${p}_lazy $(B)/bind/$$p.c -L$(B)/bind -lmany -Wl,-rpath,'$$ORIGIN' -Wl,-z,lazy && \
	  $(CC) -O1 -o $(B)/bind/$${p}_now  $(B)/bind/$$p.c -L$(B)/bind -lmany -Wl,-rpath,'$$ORIGIN' -Wl,-z,now ; done
	readelf -d $(B)/bind/call_one_lazy | grep -E 'FLAGS' || echo "call_one_lazy: no BIND_NOW flag"
	readelf -d $(B)/bind/call_one_now  | grep -E 'FLAGS'

# ---- Task 5: interpositioning ------------------------------------------------------------------
interpose: | $(B)
	$(CC) $(IFLAGS) -o $(B)/prog$(EXE) interpose/prog.c
	$(CC) $(IFLAGS) -c interpose/mymalloc_ct.c -o $(B)/mymalloc_ct.o
	$(CC) $(IFLAGS) -I interpose -o $(B)/prog_ct$(EXE) interpose/prog.c $(B)/mymalloc_ct.o
	$(CC) $(IFLAGS) -c interpose/mymalloc_lt.c -o $(B)/mymalloc_lt.o
	$(CC) $(IFLAGS) -c interpose/prog.c -o $(B)/prog.o
	$(CC) -Wl,--wrap,malloc -Wl,--wrap,free -o $(B)/prog_lt$(EXE) $(B)/prog.o $(B)/mymalloc_lt.o
	./$(B)/prog$(EXE)
	./$(B)/prog_ct$(EXE)
	./$(B)/prog_lt$(EXE)

interpose-rt: interpose
	$(CC) $(IFLAGS) -shared -fPIC -o $(B)/mymalloc.so interpose/mymalloc_rt.c -ldl
	LD_PRELOAD=./$(B)/mymalloc.so ./$(B)/prog

clean:
	rm -rf $(B)
