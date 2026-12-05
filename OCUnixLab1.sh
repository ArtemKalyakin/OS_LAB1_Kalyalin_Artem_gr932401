#!/bin/sh

EX_USAGE=64
EX_DATAERR=65
EX_NOINPUT=66
EX_UNAVAILABLE=69
EX_SOFTWARE=70
EX_CANTCREAT=73
EX_TEMPFAIL=75

usage() {
    echo "Использование: $0 file.c | file.cpp | file.tex" >&2
    echo "Пример: $0 hello.c" >&2
    echo "В исходнике должна быть строка: Output: hello" >&2
}

die() {
    code=$1
    shift
    echo "$0: $*" >&2
    exit "$code"
}

cleanup() {
    if [ -n "${tmpdir:-}" ] && [ -d "$tmpdir" ]; then
        rm -rf "$tmpdir"
    fi
    tmpdir=
}

handle_signal() {
    cleanup
    exit "$1"
}

trap 'cleanup' 0
trap 'handle_signal 129' HUP
trap 'handle_signal 130' INT
trap 'handle_signal 131' QUIT
trap 'handle_signal 143' TERM

if [ "$#" -ne 1 ]; then
    usage
    exit "$EX_USAGE"
fi

src=$1
[ -f "$src" ] || die "$EX_NOINPUT" "не нашёл файл $src"

src_dir=$(dirname "$src")
src_base=$(basename "$src")

case "$src" in
    /*) src_abs=$src ;;
    *)  src_abs=$(cd "$src_dir" && pwd)/$src_base \
        || die "$EX_NOINPUT" "не смог получить полный путь до $src" ;;
esac

outname=$(
    sed -n 's/.*Output:[[:space:]]*//p' "$src" |
    sed -n '1p' |
    sed 's/[[:space:]]*$//' |
    sed 's/[[:space:]]*\*\/$//'
)

[ -n "$outname" ] || die "$EX_DATAERR" "в файле нет строчки 'Output: <имя>'"

case "$outname" in
    .|..|*/*) die "$EX_DATAERR" "имя для выходного файла какое-то кривое: $outname" ;;
esac

[ "$outname" != "$src_base" ] \
    || die "$EX_DATAERR" "выходной файл совпадает с исходником: $outname"

case "$src_base" in
    *.c) lang=c ;;
    *.cc|*.cpp|*.cxx|*.C) lang=cxx ;;
    *.tex) lang=tex ;;
    *) die "$EX_DATAERR" "такой тип файла не поддерживается: $src" ;;
esac

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/unix-build.XXXXXX") \
    || die "$EX_TEMPFAIL" "не получилось создать временную папку"

final="$src_dir/$outname"
built=

case "$lang" in
    c)
        CC=${CC:-cc}
        command -v "$CC" >/dev/null 2>&1 \
            || die "$EX_UNAVAILABLE" "компилятор C не установлен: $CC"

        (cd "$src_dir" && "$CC" -o "$tmpdir/$outname" "$src_base") \
            || die "$EX_SOFTWARE" "C не скомпилировался: $src"

        built="$tmpdir/$outname"
        ;;

    cxx)
        CXX=${CXX:-c++}
        command -v "$CXX" >/dev/null 2>&1 \
            || die "$EX_UNAVAILABLE" "компилятор C++ не установлен: $CXX"

        (cd "$src_dir" && "$CXX" -o "$tmpdir/$outname" "$src_base") \
            || die "$EX_SOFTWARE" "C++ не скомпилировался: $src"

        built="$tmpdir/$outname"
        ;;

    tex)
        command -v pdflatex >/dev/null 2>&1 \
            || die "$EX_UNAVAILABLE" "pdflatex не установлен"

        tex_base=$(basename "$src" .tex)

        (cd "$src_dir" && pdflatex -interaction=nonstopmode -halt-on-error \
            -output-directory="$tmpdir" "$src_base") \
            || die "$EX_SOFTWARE" "TeX не собрался: $src"

        built="$tmpdir/$tex_base.pdf"
        [ -f "$built" ] \
            || die "$EX_SOFTWARE" "pdflatex почему-то не сделал $tex_base.pdf"
        ;;
esac

[ -f "$built" ] || die "$EX_SOFTWARE" "после сборки файла $built нет"

cp "$built" "$final" \
    || die "$EX_CANTCREAT" "не смог записать результат в $final"

echo "Всё, готово: $final"
exit 0
