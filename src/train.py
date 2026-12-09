import glob, joblib, pandas as pd, matplotlib.pyplot as plt
from sklearn.ensemble import RandomForestClassifier
from sklearn.model_selection import LeaveOneGroupOut, cross_val_predict
from sklearn.metrics import classification_report, accuracy_score, ConfusionMatrixDisplay
from common import FEATURES

df = pd.concat(map(pd.read_csv, glob.glob("data/S*.csv"))).dropna().drop_duplicates()
df.to_csv("dataset.csv", index=False)
print(df.label.value_counts(), "\nTotal:", len(df), "Sesi:", df.session_id.nunique())
assert df.label.nunique() == 3 and df.session_id.nunique() >= 3, "Butuh 3 label, min 3 sesi"

model = RandomForestClassifier(n_estimators=200, min_samples_leaf=3,
                               class_weight="balanced", random_state=42)
X, y = df[FEATURES], df.label
pred = cross_val_predict(model, X, y, groups=df.session_id, cv=LeaveOneGroupOut())
base = df.since_motion >= 300
occupied = y != "VACANT"
report = (f"Accuracy: {accuracy_score(y, pred):.3f}\n{classification_report(y, pred)}"
          f"Salah mati ML (baris): {(occupied & (pred=='VACANT')).sum()}\n"
          f"Salah mati PIR+timer 5 menit (baris): {(occupied & base).sum()}\n"
          f"Kosong dikenali ML: {(~occupied & (pred=='VACANT')).sum()} | "
          f"baseline: {(~occupied & base).sum()} dari {(~occupied).sum()}\n")
print(report); open("metrics.txt","w").write(report)
ConfusionMatrixDisplay.from_predictions(y, pred, xticks_rotation=20)
plt.tight_layout(); plt.savefig("confusion_matrix.png", dpi=150)
model.fit(X, y); joblib.dump(model, "model.joblib")
print(pd.Series(model.feature_importances_, FEATURES).sort_values(ascending=False))
