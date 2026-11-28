"""Evaluation of the ML signal-quality experiment on the published data set
(data/sqi_dataset.npz): firmware VALID flag against two learned gates. 

A gate *accepts* a reading. Per gate: the share of unreliable readings it
accepts (missed) and the share of reliable readings it accepts (availability).
"""

from __future__ import annotations

import numpy as np
from sklearn.ensemble import HistGradientBoostingClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.model_selection import train_test_split
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler


def rates(unreliable: np.ndarray, accepted: np.ndarray) -> tuple[float, float, int, int]:
    bad = unreliable == 1
    good = ~bad
    missed = float(np.mean(accepted[bad])) if bad.any() else float("nan")
    avail = float(np.mean(accepted[good])) if good.any() else float("nan")
    return missed, avail, int(np.sum(accepted[bad])), int(bad.sum())


def evaluate(X: np.ndarray, y: np.ndarray, gate: np.ndarray, seed: int) -> dict:
    """70/30 stratified split, fixed seeds; returns the rates per gate on the
    test set and the standardised logistic-regression coefficients."""
    idx = np.arange(y.size)
    tr, te = train_test_split(idx, test_size=0.3, random_state=seed % 2**31, stratify=y)
    logreg = make_pipeline(StandardScaler(), LogisticRegression(max_iter=2000, class_weight="balanced"))
    hgb = HistGradientBoostingClassifier(max_depth=3, max_iter=200, learning_rate=0.05,
                                         random_state=seed % 2**31, class_weight="balanced")
    logreg.fit(X[tr], y[tr])
    hgb.fit(X[tr], y[tr])
    acc_fw = gate[te] == 1
    acc_gb = hgb.predict(X[te]) == 0
    gates = {"firmware VALID flag (rule-based)": acc_fw,
             "logistic regression": logreg.predict(X[te]) == 0,
             "gradient boosting": acc_gb,
             "firmware VALID AND gradient boosting": acc_fw & acc_gb}
    return {"test_size": int(te.size), "test_unreliable": int(y[te].sum()),
            "gates": {name: rates(y[te], acc) for name, acc in gates.items()},
            "coef": logreg[-1].coef_[0]}
