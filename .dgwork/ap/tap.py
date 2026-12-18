import argparse
ap = argparse.ArgumentParser()
ap.add_argument("frame")
args = ap.parse_args()
print("frame", args.frame)
