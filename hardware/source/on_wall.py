"""Makes model_on_wall.json for the cutaway: the light sensor sits on a meter and every unused cable hole has a plug.

    python on_wall.py model.json model_on_wall.json
"""
import copy, json, sys

model = json.load(open(sys.argv[1], encoding="utf-8"))
METER = {"x": 36, "y": 6, "z": 50}         # how far the light sensor moves, onto the meter's window
extra = None
for body in model["bodies"]:
    if body["id"].endswith(("#meter_head", "#meter_cap")):
        for i, axis in enumerate("xyz"):
            body["matrix"][12 + i] += METER[axis]
        for i in (0, 1, 4, 5):             # half a turn, so that its cable leaves toward the monitor
            body["matrix"][i] *= -1
    if body["id"].endswith("#plugs[0]"):
        extra = copy.deepcopy(body)
extra["id"] = extra["id"].replace("[0]", "[2]")
extra["matrix"][12] -= 6                   # from hole 2 to hole 1
model["bodies"].append(extra)
json.dump(model, open(sys.argv[2], "w", encoding="utf-8"))
