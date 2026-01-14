from AAG import*
from pathlib import Path
import sys
file_name=sys.argv[1]
base_name = Path(file_name).stem
# file_name="gen53.aag"
aag =read_in(file_name)
aag.preprocess()
aag.taint_aag()
aag.save_tainted_aag(base_name+"_property.aag")
aag.save_design_aag(base_name+ "_design.aag")

# aag.save_to_file("a10-p23.aag.copy")
