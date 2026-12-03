#!/bin/bash
fonc ()
{
reset=20
x=10
echo $reset
echo $x
local x reset
reset=30
x=50
echo $reset
echo $x
}

fonc
echo $reset
echo $x
