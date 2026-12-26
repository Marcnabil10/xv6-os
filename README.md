# fsisolation

Writes two interleaved files crossing the second doubly-indirect subtree, verifies every byte, then unlinks one file while it is still open and checks that all other large files remain intact.

This optional regression test runs in a temporary copy of the current committed fs branch. It does not modify the kernel, official tests, grading scripts, or the original Makefile.

From the repository root on the fs branch:

```sh
bash team-tests/fsisolation/run.sh
```

At the xv6 shell, enter `fsisolation`. Expected final line: `fsisolation: OK`. Exit QEMU using Ctrl+A, then X. If a test fails, inspect the output before committing.

After reviewing the code and running the test, stage and commit the test files using your own GitHub-linked Git identity:

```sh
git add team-tests/fsisolation
git diff --cached --check
git diff --cached --stat
git commit -m "Add interleaved large-file isolation regression test"
git push origin fs
```

Confirm the remote branch and commit author after pushing. Recreate the lab submission ZIP from the final committed branch if these files are included in the submission.
