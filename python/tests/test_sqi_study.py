"""ML signal-quality experiment on the published data set
(experiment, not a product requirement).""" 

from __future__ import annotations

from pathlib import Path

import numpy as np

from poxi.sqi import evaluate

DATA = Path(__file__).resolve().parents[2] / "data" / "sqi_dataset.npz"


def test_study_reproduces_the_published_finding():
    with np.load(DATA) as f:
        X, y, gate, seed = f["X"], f["y"], f["gate"], int(f["seed"])
        names = list(f["features"])
    assert X.shape == (600, len(names)) and np.isfinite(X).all()
    assert set(np.unique(y)) == {0, 1} and set(np.unique(gate)) <= {0, 1}
    res = evaluate(X, y, gate, seed)["gates"]
    fw = res["firmware VALID flag (rule-based)"]
    both = res["firmware VALID AND gradient boosting"]
    # the learned gate on top of the firmware flag lets fewer unreliable readings
    # through, and costs availability: the trade-off the report states
    assert both[0] < fw[0] - 0.05
    assert both[1] < fw[1]
