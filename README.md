# REGEX Engine

This is a mini-project to learn more on Regex engines and how they work from inside.

In this presuit, I have built a small regex engine which would work on small set of regular expressions

I experimented with a particularly different way of mapping the automata, usually the automata is mapped into pointers and left as NFA, but here I tried to convert it into a DFA, represented as an multidimensional array, with multiple class representations, dependent on the particular NFA, so this design is not very conventional as well as not very battle-tested like others, it might perform better in certain cases, and perform worse in certain cases. This can be viewed as a lower level primite which could be used to build upon on more efficient engines. 

#TO-DO 
---
I should add a Makefile and make sure it compiles and add the instruction to compile here 
--- 
