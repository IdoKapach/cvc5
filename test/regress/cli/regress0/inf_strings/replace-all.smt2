; EXPECT: unsat
(set-logic ALL)

(declare-const x InfString)

; "abcbcb..." -> "adcdcd..."
(assert (= x (inf_str.replace_all (inf_str.const "ab" "cb") "b" "d")))
(assert (not (= x (inf_str.const "ad" "cd"))))

(check-sat)
