#[derive(Debug, PartialEq)]
struct Mass(u8, u8);

fn vote(a: bool, b: bool) -> (bool, Mass) {
    let mass = if a == b {
        Mass(u8::from(a), 1)
    } else {
        Mass(1, 2)
    };
    (a || b, mass)
}

#[test]
fn examples() {
    assert_eq!(vote(false, false), (false, Mass(0, 1)));
    assert_eq!(vote(false, true), (true, Mass(1, 2)));
    assert_eq!(vote(true, false), (true, Mass(1, 2)));
    assert_eq!(vote(true, true), (true, Mass(1, 1)));
}
