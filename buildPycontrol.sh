#!/bin/sh
mkdir dist
cd libuniversalcan
python setup.py build_ext --inplace
cd ..
cp libuniversalcan/py*.cpython* -v dist/
