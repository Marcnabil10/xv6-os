# pidlife

Tests the shared PID page in the xv6 page table lab.

## Test cases

- Compare getpid() and ugetpid().
- Check USYSCALL page permissions.
- Check separate physical pages for child processes.
- Verify that the PID remains correct after exec().

## Running the test

From the repository root on the pgtbl branch:

```bash
bash team-tests/pidlife/run.sh
```

Inside the xv6 shell, run:

```bash
pidlife
```

Expected output:

```text
pidlife: concurrent children OK
pidlife: exec preserves PID OK
pidlife: OK
```

The test runs in a temporary directory without modifying
the original kernel or Makefile.