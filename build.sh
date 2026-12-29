#!/bin/sh
# Builds the app and the emaki command into dist/.
. ./env.sh
mkdir -p dist/bin
V=$(sed -n 's/^ *version: "\(.*\)"/\1/p' package.blood)
grep -q "VERSION: str = \"$V\"" src/guide.blood || { echo "src/guide.blood has another version than package.blood ($V)"; exit 1; }
blood build -o dist/Emaki.exe || exit 1
blood build emaki.cli.main -o dist/bin/emaki.exe || exit 1
# Windows shows name and version in the properties of a program.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File native/stamp.ps1 "$V" || exit 1
# Both are linked as window programs; the command has to be one of the console, or shells do not wait for it.
node -e 'const fs=require("fs"),f="dist/bin/emaki.exe",b=fs.readFileSync(f);b.writeUInt16LE(3,b.readUInt32LE(0x3c)+24+68);fs.writeFileSync(f,b)'
dist/bin/emaki.exe skill > agents/emaki/SKILL.md
rm -rf dist/fonts dist/sounds dist/agents
cp -r fonts sounds agents dist/
