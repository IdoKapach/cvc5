; EXPECT: unsat
(set-logic ALL)

; "a" + "ba"^w and "ab"^w are the same infinite string "abab..."
(assert (not (= (inf_str.const "a" "ba") (inf_str.const "" "ab"))))

(check-sat)
