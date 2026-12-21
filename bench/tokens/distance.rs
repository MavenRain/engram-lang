fn distance(a: u64, b: u64) -> u64 {
    a.abs_diff(b)
}

#[test]
fn examples() {
    assert_eq!(distance(0, 0), 0);
    assert_eq!(distance(2, 7), 5);
    assert_eq!(distance(7, 2), 5);
    assert_eq!(distance(u64::MAX, 0), u64::MAX);
}
