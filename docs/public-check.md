# Public repository checks

Use a full clone. Before committing, stage only the intended changes and run these commands from the repository root with Python 3 and Git.

```sh
git diff --cached
python -m unittest discover -s tests -p test_public.py
python scripts/check_public.py
```

The check reads the staged snapshot and all commits reachable from HEAD. It ignores unstaged edits and untracked files. Use GitHub noreply addresses for both author and committer. The offline rules flag personal email, common credential formats, local paths, Bluetooth addresses, backup filenames and links to other repositories under this owner. The link rule is conservative because it cannot determine repository visibility offline.

Three upstream license texts include public attribution addresses. The email check allows only those exact reviewed file paths and Git blob IDs. If a notice changes, review the upstream text before updating its ID in the script.

Diagnostics identify objects by short Git ID and give line numbers for text. Use `git ls-files --stage` for the index or `git rev-list --objects HEAD` for historical objects. Inspect matches locally. Remove sensitive content before pushing. If a credential was published, revoke it and [report privately](../SECURITY.md).

The read-only workflow runs on pushes and pull requests. It detects possible disclosures after upload. It cannot prevent publication, inspect screenshot pixels or reliably identify every sensitive value. Review binary files and release archives separately.
