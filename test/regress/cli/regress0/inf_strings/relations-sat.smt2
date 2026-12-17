; EXPECT: sat
(set-logic ALL)

(declare-const x InfString)
(declare-const y InfString)

; x = "aabbb...", y = "aabab..."
(assert (= x (inf_str.const "aa" "b")))
(assert (= y (inf_str.const "a" "ab")))

(assert (inf_str.contains x "abb"))
(assert (inf_str.prefix "aab" x))
(assert (inf_str.lt y x))
(assert (inf_str.leq y x))
(assert (not (inf_str.contains y "bb")))

(check-sat)
