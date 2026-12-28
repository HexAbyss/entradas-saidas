# Security

The program keeps companies' tax data on your computer, so please report a flaw privately.

## Reporting

Use **Security > Report a vulnerability** on this repository's GitHub page. Please do not open a public issue for it. Say what you found, how to reproduce it and which version you used. Never attach a real database, list or report; reproduce the problem with made-up data.

A maintainer will answer as soon as they can. This is a small project, so there is no fixed response time.

## What is in scope

- The code in this repository and the build script.
- How the program reads CSV files, stores its database and writes PDF files.
- The updates: what is downloaded, how its signature is checked and how files are replaced ([docs/UPDATING.md](docs/UPDATING.md)).

## Keeping your data safe

- The database is not encrypted. Protect the Windows account and lock the computer when you leave it.
- Keep copies of the database somewhere only you and your office can reach.
- Check the recipient before sending an exported report.
