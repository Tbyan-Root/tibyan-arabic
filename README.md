# تبيان-عربي — مكتبة معالجة النص العربي

مكتبة بلغة C11: تطبيع النص العربي، التشكيل، التقطيع، تشكيل الحروف، المقارنة، وكشف اللغة.
المشروع كله داخل مجلد [`tibyan-arabic/`](tibyan-arabic/)، والشرح الكامل في
[`tibyan-arabic/README.md`](tibyan-arabic/README.md).

## البناء

من داخل `tibyan-arabic/`:

```sh
make          # يبني libtibyan_arabic.a
make test     # اختبارات tests/test_arabic.c
make bench    # bench/benchmark.c
make clean
```

الواجهة العامة في [`tibyan-arabic/src/tibyan_arabic.h`](tibyan-arabic/src/tibyan_arabic.h).

## الرخصة

MIT — انظر [LICENSE](LICENSE).
