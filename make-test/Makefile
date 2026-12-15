# GNU make based test suite for sflock.
#
# The test cases are expressed as regular make targets: the target name is
# the test case slug, and the test runner is make itself.
#
# Requirements: GNU make 4.4 or newer (.ONESHELL). On macOS, install GNU
# make via "brew install make" (the system make is 3.81 and lacks
# .ONESHELL); it is then available as gmake.
#
# Usage (from the repository root):
#   make test                 # run all tests (plain output)
#   make test tap             # run all tests with TAP 14 output
#   gmake -C make-test -s     # run all tests
#   gmake -C make-test tap    # run all tests with TAP 14 output
#   gmake -C make-test -s <slug>     # run a single test, e.g. "runs-command"

# Each recipe runs as a single shell invocation, so variables and control
# flow persist within a test.
.ONESHELL:
SHELL := /bin/sh

# Path to the sflock binary under test.
SFL := ../sflock

# Scratch directory for test artifacts, created per recipe. An EXIT trap
# removes it when the recipe's shell exits, so cleanup happens whether the
# test passes or fails (an early "exit 1" would otherwise skip any manual
# cleanup).
SCRATCH_CMD := SCRATCH=$$(mktemp -d); trap 'rm -rf "$$SCRATCH"' EXIT

# Product tests: only read the binary, safe to run in parallel with -j.
PRODUCT_TESTS := no-args \
	 one-arg \
	 usage-goes-to-stderr \
	 runs-command \
	 lock-file-created \
	 lock-file-mode \
	 propagates-exit-code \
	 passes-spaces \
	 missing-command \
	 lock-failure \
	 read-only-dir \
	 lock-path-is-dir \
	 second-waits-for-first \
	 serializes-concurrent-runs \
	 reacquires-immediately \
	 includes-fcntl

# Build-system tests: mutate the parent build state (remove/rebuild the
# binary), so they must run sequentially and only when no product tests are
# running. They are ordered: clean-build first (ensures a fresh build),
# install second (needs the binary), clean last (removes artifacts).
BUILD_TESTS := clean-build \
	 install \
	 clean

# Combined list of all tests, in the order they appear in the TAP report.
TESTS := $(PRODUCT_TESTS) $(BUILD_TESTS)

.PHONY: all
## Runs all tests: product tests in parallel (safe with -j), then build
## tests sequentially (forced -j1 internally). Since test-build depends on
## test-product, the ordering is enforced even with -j. Cleans up marker
## files created by the test recipes.
all: test-build
	@rm -f $(TESTS) $(addsuffix .raw, $(TESTS)) $(addsuffix .skip, $(TESTS))

.PHONY: test-product
## Runs the product tests. These are parallel-safe and can be run with -j.
test-product: $(PRODUCT_TESTS)
	@printf 'All product tests passed.\n'

.PHONY: test-build
## Runs the build-system tests sequentially. Forces -j1 to prevent races.
## Depends on test-product so that with -j, product tests finish first.
test-build: test-product
	@$(MAKE) -j1 $(BUILD_TESTS)
	@printf 'All build tests passed.\n'

.PHONY: tap
## Runs all tests and emits a TAP 14 report. Product tests run in parallel,
## build tests run sequentially. Each test creates marker files in the
## current directory ($@ on success, $@.raw for diagnostics, $@.skip for
## skips); an EXIT trap generates the TAP report from these markers and
## cleans them up, so the report is produced even if make aborts early.
tap:
	@rm -f $(TESTS) $(addsuffix .raw, $(TESTS)) $(addsuffix .skip, $(TESTS)); \
	$(MAKE) -s build; \
	trap ' \
	    echo "TAP version 14"; \
	    echo "1..$(words $(TESTS))"; \
	    n=0; fails=0; \
	    for t in $(TESTS); do \
	        n=$$((n + 1)); \
	        if [ -f "$$t" ]; then \
	            skip=$$(cat "$$t.skip" 2>/dev/null); \
	            if [ -n "$$skip" ]; then \
	                echo "ok $$n - $$t # skip $$skip"; \
	            else \
	                echo "ok $$n - $$t"; \
	            fi; \
	        elif [ -f "$$t.raw" ]; then \
	            echo "not ok $$n - $$t"; \
	            sed "s/^/# /" "$$t.raw"; \
	            fails=$$((fails + 1)); \
	        else \
	            echo "not ok $$n - $$t # TODO did not run"; \
	            fails=$$((fails + 1)); \
	        fi; \
	    done; \
	    rm -f $(TESTS) $(addsuffix .raw, $(TESTS)) $(addsuffix .skip, $(TESTS)); \
	    exit $$fails \
	' EXIT; \
	for t in $(PRODUCT_TESTS); do \
	    $(MAKE) -s $$t >/dev/null & \
	done; \
	wait; \
	for t in $(BUILD_TESTS); do \
	    $(MAKE) -s $$t >/dev/null; \
	done

.PHONY: build
## Builds the binary under test, so a single test can be run on its own.
build:
	@make -C .. >/dev/null

# Every product test depends on the binary being built, so that a single test
# can be run on its own (e.g. "gmake -C make-test -s runs-command").
$(PRODUCT_TESTS): build

# Build tests must not depend on build, because they manage the build state
# themselves (clean-build removes and rebuilds, clean removes).
$(BUILD_TESTS):

.PHONY: $(PRODUCT_TESTS) $(BUILD_TESTS)

# ---------------------------------------------------------------------------
# Argument-handling tests.
# ---------------------------------------------------------------------------

.PHONY: no-args
## No arguments: exit 1, usage on stderr.
no-args:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	out=$$("$(SFL)" 2>"$$SCRATCH/err.txt"); rc=$$?
	[ $$rc -eq 1 ] || { printf 'expected exit code 1, got %s\n' $$rc; exit 1; }
	case "$$(cat "$$SCRATCH/err.txt")" in *"LOCKFILENAME COMMAND [ARGS]..."*) ;; *) printf 'usage message missing\n'; exit 1;; esac
	[ "$$out" = "" ] || { printf 'expected empty stdout, got [%s]\n' "$$out"; exit 1; }
	touch $@

.PHONY: one-arg
## Only the lock filename: same usage error.
one-arg:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	out=$$("$(SFL)" "$$SCRATCH/x.lock" 2>"$$SCRATCH/err.txt"); rc=$$?
	[ $$rc -eq 1 ] || { printf 'expected exit code 1, got %s\n' $$rc; exit 1; }
	case "$$(cat "$$SCRATCH/err.txt")" in *"LOCKFILENAME COMMAND [ARGS]..."*) ;; *) printf 'usage message missing\n'; exit 1;; esac
	[ "$$out" = "" ] || { printf 'expected empty stdout, got [%s]\n' "$$out"; exit 1; }
	touch $@

.PHONY: usage-goes-to-stderr
## Usage goes to stderr, not stdout.
usage-goes-to-stderr:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	out=$$("$(SFL)" 2>/dev/null)
	[ "$$out" = "" ] || { printf 'expected empty stdout, got [%s]\n' "$$out"; exit 1; }
	touch $@

# ---------------------------------------------------------------------------
# Locking tests.
# ---------------------------------------------------------------------------

.PHONY: runs-command
## Runs the command and propagates its output.
runs-command:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	out=$$("$(SFL)" "$$SCRATCH/t.lock" echo hello); rc=$$?
	[ $$rc -eq 0 ] || { printf 'expected exit code 0, got %s\n' $$rc; exit 1; }
	[ "$$out" = "hello" ] || { printf 'expected output [hello], got [%s]\n' "$$out"; exit 1; }
	touch $@

.PHONY: lock-file-created
## The lock file is created.
lock-file-created:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	"$(SFL)" "$$SCRATCH/t2.lock" true
	[ -e "$$SCRATCH/t2.lock" ] || { printf 'lock file was not created\n'; exit 1; }
	touch $@

.PHONY: lock-file-mode
## The lock file has mode 0666 masked by the umask.
lock-file-mode:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	"$(SFL)" "$$SCRATCH/t3.lock" true
	expected=$$(printf '%o' $$((0666 & ~$$(umask))))
	actual=$$(stat -f '%Lp' "$$SCRATCH/t3.lock" 2>/dev/null || stat -c '%a' "$$SCRATCH/t3.lock")
	[ "$$actual" = "$$expected" ] || { printf 'expected mode [%s], got [%s]\n' "$$expected" "$$actual"; exit 1; }
	touch $@

.PHONY: propagates-exit-code
## The exit status of the command is propagated unchanged.
propagates-exit-code:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	"$(SFL)" "$$SCRATCH/t.lock" false 2>/dev/null; rc=$$?
	[ $$rc -eq 1 ] || { printf 'expected exit code 1, got %s\n' $$rc; exit 1; }
	"$(SFL)" "$$SCRATCH/t.lock" sh -c 'exit 42' 2>/dev/null; rc=$$?
	[ $$rc -eq 42 ] || { printf 'expected exit code 42, got %s\n' $$rc; exit 1; }
	touch $@

.PHONY: passes-spaces
## Arguments with spaces are passed through intact.
passes-spaces:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	out=$$("$(SFL)" "$$SCRATCH/t.lock" echo "hello world" 2>/dev/null)
	[ "$$out" = "hello world" ] || { printf 'expected [hello world], got [%s]\n' "$$out"; exit 1; }
	touch $@

.PHONY: missing-command
## A command that cannot be executed fails with exit 1 and an error.
missing-command:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	err=$$("$(SFL)" "$$SCRATCH/t.lock" nosuchcommand12345 2>&1 >/dev/null); rc=$$?
	[ $$rc -eq 1 ] || { printf 'expected exit code 1, got %s\n' $$rc; exit 1; }
	case "$$err" in *nosuchcommand12345*) ;; *) printf 'error message [%s] lacks the command name\n' "$$err"; exit 1;; esac
	touch $@

.PHONY: lock-failure
## Lock file in a nonexistent directory: fail closed, do not execute.
lock-failure:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	err=$$("$(SFL)" "$$SCRATCH/no-such-dir/l.lock" echo SHOULD-NOT-RUN 2>&1 >/dev/null); rc=$$?
	[ $$rc -eq 1 ] || { printf 'expected exit code 1, got %s\n' $$rc; exit 1; }
	case "$$err" in *"Cannot lock"*) ;; *) printf 'error message [%s] lacks "Cannot lock"\n' "$$err"; exit 1;; esac
	case "$$err" in *SHOULD-NOT-RUN*) printf 'command ran despite lock failure\n'; exit 1;; esac
	touch $@

.PHONY: read-only-dir
## Lock file in a read-only directory: fail closed, do not execute.
read-only-dir:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	mkdir "$$SCRATCH/ro-dir"
	chmod 555 "$$SCRATCH/ro-dir"
	if [ "$$(id -u)" -ne 0 ]; then
	    err=$$("$(SFL)" "$$SCRATCH/ro-dir/l.lock" echo SHOULD-NOT-RUN 2>&1 >/dev/null); rc=$$?
	    [ $$rc -eq 1 ] || { printf 'expected exit code 1, got %s\n' $$rc; exit 1; }
	    case "$$err" in *"Cannot lock"*) ;; *) printf 'error message [%s] lacks "Cannot lock"\n' "$$err"; exit 1;; esac
	    case "$$err" in *SHOULD-NOT-RUN*) printf 'command ran despite lock failure\n'; exit 1;; esac
	    touch $@
	else
	    echo 'running as root' > $@.skip
	    touch $@
	fi
	chmod 755 "$$SCRATCH/ro-dir"

.PHONY: lock-path-is-dir
## Lock path is a directory: fail closed, do not execute.
lock-path-is-dir:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	mkdir "$$SCRATCH/adir"
	err=$$("$(SFL)" "$$SCRATCH/adir" echo SHOULD-NOT-RUN 2>&1 >/dev/null); rc=$$?
	[ $$rc -eq 1 ] || { printf 'expected exit code 1, got %s\n' $$rc; exit 1; }
	case "$$err" in *"Cannot lock"*) ;; *) printf 'error message [%s] lacks "Cannot lock"\n' "$$err"; exit 1;; esac
	case "$$err" in *SHOULD-NOT-RUN*) printf 'command ran despite lock failure\n'; exit 1;; esac
	touch $@

# ---------------------------------------------------------------------------
# Concurrency tests.
# ---------------------------------------------------------------------------

.PHONY: second-waits-for-first
## A second sflock must wait while the lock is held by the first.
second-waits-for-first:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	rm -f "$$SCRATCH/excl.lock" "$$SCRATCH/excl.entered" "$$SCRATCH/excl.done"
	( "$(SFL)" "$$SCRATCH/excl.lock" sh -c 'touch "$$1"; sleep 3; rm -f "$$1"' sh "$$SCRATCH/excl.entered"; touch "$$SCRATCH/excl.done" ) &
	tries=0
	while [ ! -e "$$SCRATCH/excl.entered" ] && [ $$tries -lt 100 ]; do sleep 0.1; tries=$$((tries + 1)); done
	start=$$(date +%s)
	"$(SFL)" "$$SCRATCH/excl.lock" echo blocked-test >/dev/null 2>&1
	end=$$(date +%s)
	waited=$$((end - start))
	[ $$waited -ge 1 ] || { printf 'second invocation did not wait (waited %ss)\n' $$waited; exit 1; }
	while [ ! -e "$$SCRATCH/excl.done" ]; do sleep 0.1; done
	touch $@

.PHONY: serializes-concurrent-runs
## N concurrent invocations serialize without overlapping critical sections.
serializes-concurrent-runs:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	rm -f "$$SCRATCH/many.lock" "$$SCRATCH/many.log"
	n=6; i=0
	while [ $$i -lt $$n ]; do
	    "$(SFL)" "$$SCRATCH/many.lock" sh -c 'printf "%s %s start\n" "$$(date +%s)" "$$" >> "$$1"; sleep 1; printf "%s %s end\n" "$$(date +%s)" "$$" >> "$$1"' sh "$$SCRATCH/many.log" &
	    i=$$((i + 1))
	done
	wait
	lines=$$(grep -c ' start$$' "$$SCRATCH/many.log")
	[ "$$lines" = "$$n" ] || { printf 'expected %s runs, got %s\n' $$n $$lines; exit 1; }
	overlaps=$$(awk '$$3 == "start" { starts[$$2] = $$1 } $$3 == "end" { ends[$$2] = $$1 } END { n = 0; for (pid in starts) { n++; pids[n] = pid }; bad = 0; for (i = 1; i <= n; i++) for (j = i+1; j <= n; j++) if (starts[pids[i]] < ends[pids[j]] && starts[pids[j]] < ends[pids[i]]) bad++; print bad }' "$$SCRATCH/many.log")
	[ "$$overlaps" = "0" ] || { printf '%s overlapping critical sections\n' $$overlaps; exit 1; }
	touch $@

.PHONY: reacquires-immediately
## After all holders are gone, a fresh sflock acquires immediately.
## We use a 2-second ceiling rather than an exact 0-second check because
## date +%s has 1-second granularity: crossing a second boundary would make
## a truly instant acquisition appear to take 1s.
reacquires-immediately:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	rm -f "$$SCRATCH/many.lock"
	start=$$(date +%s)
	"$(SFL)" "$$SCRATCH/many.lock" true
	end=$$(date +%s)
	elapsed=$$((end - start))
	[ $$elapsed -le 2 ] || { printf 'acquisition took %ss (expected immediate)\n' $$elapsed; exit 1; }
	touch $@

# ---------------------------------------------------------------------------
# Portability and build hygiene tests.
# ---------------------------------------------------------------------------

.PHONY: includes-fcntl
## The source includes the headers it uses (<fcntl.h> for open()/O_CREAT).
includes-fcntl:
	exec 2> $@.raw
	grep -q '#include <fcntl.h>' ../sflock.c || { printf 'sflock.c lacks #include <fcntl.h>\n'; exit 1; }
	touch $@

.PHONY: clean-build
## The build produces no warnings and succeeds.
clean-build:
	exec 2> $@.raw
	rm -f ../sflock ../sflock.d
	make -C .. >/dev/null || { printf 'build failed\n'; exit 1; }
	touch $@

.PHONY: install
## make install with a test prefix places the binary and man page correctly.
## The Makefile uses the portable "install file directory" form, so this test
## runs on all platforms.
install:
	$(SCRATCH_CMD)
	exec 2> $@.raw
	prefix="$$SCRATCH/prefix/"
	make -C .. install PREFIX="$$prefix" >/dev/null || { printf 'make install failed\n'; exit 1; }
	[ -x "$$prefix/bin/sflock" ] || { printf 'binary missing after install\n'; exit 1; }
	[ -f "$$prefix/share/man/man1/sflock.1" ] || { printf 'man page missing after install\n'; exit 1; }
	touch $@

.PHONY: clean
## make clean removes the binary and dependency file.
clean:
	exec 2> $@.raw
	make -C .. clean >/dev/null
	[ ! -e ../sflock ] && [ ! -e ../sflock.d ] || { printf 'sflock or sflock.d still present after clean\n'; exit 1; }
	touch $@