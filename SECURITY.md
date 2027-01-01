# Security

Please report a security fault in private: open the
[Security tab](https://github.com/alexios-angel/headstart/security) of this repository and choose
"Report a vulnerability". Then only the maintainer can read it. An issue is public, so that others would
know of the fault before there is a mend for it.

Say which version of Headstart you have, your compiler and your system, and what a program has to do to be
hit. The smallest program that shows it helps most.

**What counts:** a program keeps all rules of the standard, and Headstart still reads or writes memory that
it must not touch, gives memory back twice, or never comes to an end. A program that breaks a rule itself,
for example with an index behind the end, can do all of that, too. `-DHEADSTART_CHECKS=1` finds most of
these mistakes.

**What you get:** only the newest version gets mends, and each of them comes in the next one. The
[release notes](docs/release-notes.md) say who is affected and what to do until the update.
