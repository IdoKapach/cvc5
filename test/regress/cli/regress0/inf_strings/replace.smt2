; EXPECT: unsat
(set-logic ALL)

(declare-const x InfString)

; "abccc..." -> "adccc..."
(assert (= x (inf_str.replace (inf_str.const "ab" "c") "b" "d")))
(assert (not (= x (inf_str.const "ad" "c"))))

(check-sat)
