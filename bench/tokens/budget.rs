struct Budget(u64);
struct Used(u64);

fn remaining(budget: Budget, used: Used) -> (bool, u64) {
    (used.0 <= budget.0, budget.0.saturating_sub(used.0))
}

#[test]
fn examples() {
    assert_eq!(remaining(Budget(2), Used(3)), (false, 0));
    assert_eq!(remaining(Budget(3), Used(3)), (true, 0));
    assert_eq!(remaining(Budget(9), Used(4)), (true, 5));
    assert_eq!(remaining(Budget(u64::MAX), Used(0)), (true, u64::MAX));
}
