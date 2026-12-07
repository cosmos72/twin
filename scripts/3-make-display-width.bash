#!/usr/bin/env bash

SCHEME='chezscheme --script'

if [ ! -f txt/EastAsianWidth.txt ]; then
  echo "missing file txt/EastAsianWidth.txt, please run scripts/0-download.bash"
  exit 1
fi
if [ ! -f txt/UnicodeData.txt ]; then
  echo "missing file txt/UnicodeData.txt, please run scripts/0-download.bash"
  exit 1
fi

grep '^[0-9A-F]' < txt/EastAsianWidth.txt | \
  cut -b1-18 | grep '; [FW]' | cut -d';' -f1 | tr -d ' ' | \
  sed -E -e 's/^([0-9A-Fa-f]*)\.\.([0-9A-Fa-f]*)$/(#x\1 . #x\2)/' -e 's/^([0-9A-Fa-f]*)$/#x\1/' > txt/width2.scm


grep -e ';Cc;' -e ';Cf;' -e ';Zl;' -e ';Zp;' < txt/UnicodeData.txt | \
  cut -d';' -f1 | sed -E -e 's/^(.*)$/#x\1/' > txt/width0.scm


exec > libs/libtutf/display_width.h

cat <<EOF
/**
 *  display_width.h  --  compute display width of UTF-32 (Unicode) characters
 *
 *  PLEASE DO NOT EDIT!
 *
 *  This file was automatically generated from http://unicode.org/Public/UNIDATA/EastAsianWidth.txt
 *  and from https://www.unicode.org/Public/UNIDATA/UnicodeData.txt
 *  using the script twin/scripts/3-make-display-width.bash
 *
 *  All changes to this file will be lost when the script is re-executed.
 */

#ifndef TUTF_DISPLAY_WIDTH_H
#define TUTF_DISPLAY_WIDTH_H

/* clang-format off */

EOF

$SCHEME /dev/stdin << EOF

;; bitmap of wide codepoints
(define w (make-bytevector #x20000 0))

;; hash table of zero-width codepoints
(define zht (make-eqv-hashtable))

;; these codepoints are always wide, do not analyze them
;; TODO: detect them automatically from txt/width2.scm and (always-wide0?)
(define (always-wide? n)
  (or (fx<=? #x2F00 n #x2FD5)
      (fx<=? #x3250 n #xA48C)
      (fx<=? #xAC00 n #xD7A3)
      (fx<=? #xF900 n #xFAFF)
      (fx<=? #x17000 n #x18CDA)
      (fx<=? #x18E00 n #x19191)
      (fx<=? #x1B000 n #x1B128)
      (fx<=? #x1B170 n #x1B2FB)
      (fx<=? #x1F442 n #x1F4FC)
      (fx<=? #x1F947 n #x1F9FF)
      (fx<=? #x20000 n #x3FFFF)))

(define (always-wide0? n)
  (or (fx<=? #x3400 n #x4DBF)
      (fx<=? #x4E00 n #x9FFF)
      (fx<=? #xF900 n #xFAFF)
      (fx<=? #x20000 n #x3FFFF)))
      
(let ((in (open-input-file "txt/width2.scm")))
  (do ((obj (read in) (read in)))
      ((eof-object? obj))
    (if (pair? obj)
      (let ((lo (car obj))
            (hi (cdr obj)))
        (do ((i lo (fx1+ i)))
            ((fx>? i hi))
          (unless (always-wide? i)
            (bytevector-u8-set! w i 1))))
      (unless (always-wide? obj)
       (bytevector-u8-set! w obj 1))))
  (close-port in))

(let ((in (open-input-file "txt/width0.scm")))
  (do ((obj (read in) (read in)))
      ((not (fixnum? obj)))
    (hashtable-set! zht obj #t)))

(let ((ranges '((#x180B . #x180F)      ; variation selectors for Mongolian
                (#xFDD0 . #xFDEF)      ; noncharacters
                (#xFE00 . #xFE0F)      ; variation selectors
                (#xE0001 . #xE0001)    ; language tag, deprecated
                (#xE0020 . #xE007F)    ; tags for national flags, used as zero-width modifiers after #x1F3F4 WAVING BLACK FLAG
                (#xE0100 . #xE01EF)))) ; variation selectors supplement
  (do ((l ranges (cdr l)))
      ((null? l))
    (let ((lo (caar l))
          (hi (cdar l)))
      (do ((i lo (fx1+ i)))
          ((fx>? i hi))
        (hashtable-set! zht i #t)))))

(do ((i #xFFFE (fx+ i #x10000))) ; noncharacters #x**FFFE, #x**FFFF
    ((fx>? i #x10FFFE))
  (hashtable-set! zht       i  #t)
  (hashtable-set! zht (fx1+ i) #t))

(define p 2326)
(define v (make-vector p '()))
(define (phash x) (fxmod x p))

(printf "#define width_prime ~s\n\n" p)

(display "typedef struct {
  trune rune1, rune2, rune3;
  byte width1, width2, width3;
} width_hashentry;\n\n")

;; store wide codepoints into v
(let ((len (bytevector-length w)))
  (do ((i 127 (fx1+ i))) ;; skip codepoints 0 ... 126, they are hardcoded
      ((fx>=? i len))
    (unless (fxzero? (bytevector-u8-ref w i))
      (let ((k (phash i)))
        (vector-set! v k (cons* i 2 (vector-ref v k)))))))

;; store zero-width codepoints into v
(let* ((keys (hashtable-keys zht))
       (len  (vector-length keys)))
  (do ((i 0 (fx1+ i)))
      ((fx>=? i len))
    (let ((key (vector-ref keys i)))
      ;; skip codepoints 0 ... 126, they are hardcoded
      (when (fx>=? key 127)
        (let ((k (phash key)))
          (vector-set! v k (cons* key 0 (vector-ref v k))))))))


(display "static const width_hashentry width_table[] = {\n")
(do ((i 0 (fx1+ i)))
    ((fx>=? i p))
  (let ((l (vector-ref v i)))
    (if (null? l)
      (display "  {0,0,0,0,0,0},\n")
      (let ((other (cddr l)))
        (if (null? other)
          (printf "  {0x~x, 0, 0, ~s, 0, 0},\n" (car l) (cadr l))
          (let ((other2 (cddr other)))
            (if (null? other2)
              (printf "  {0x~x, 0x~x, 0, ~s, ~s, 0},\n" (car l) (car other) (cadr l) (cadr other))
              (if (null? (cddr other2))
                (printf "  {0x~x, 0x~x, 0x~x, ~s, ~s, ~s},\n" (car l) (car other) (car other2) (cadr l) (cadr other) (cadr other2))
                (error 'make-display-width "hash collision, please find a different prime")))))))))

(display "};\n\n")

EOF

cat << EOF
#endif /* TUTF_DISPLAY_WIDTH_H */
EOF

exit 0


