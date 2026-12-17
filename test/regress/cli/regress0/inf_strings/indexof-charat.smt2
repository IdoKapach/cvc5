; EXPECT: sat
(set-logic ALL)

(declare-const x InfString)

; "xabcabca..."
(assert (= x (inf_str.const "x" "abc")))
(assert (= (inf_str.indexof x "ca" 0) 3))
(assert (= (inf_str.indexof x "ca" 4) 6))
(assert (= (inf_str.charat x 4) "a"))

(check-sat)
