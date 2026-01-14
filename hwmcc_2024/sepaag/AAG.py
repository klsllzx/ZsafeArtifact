import re
from collections import defaultdict
import copy


class Header:
    def __init__(self, max_idx: int, nIn: int, nLatch: int, nOut: int, nAnd: int, nBad: int, nCon: int):
        self.max_var_index = max_idx
        self.inputs = nIn
        self.latches = nLatch
        self.outputs = nOut
        self.ands = nAnd
        self.bads = nBad
        self.constraints = nCon
    def __repr__(self):
        return f"aag {self.max_var_index} {self.inputs} {self.latches} {self.outputs} {self.ands} {self.bads} {self.constraints}"



class aag_Latch:
    def __init__(self, _var:int, _next: int, _init: int):
        self.var = _var
        self.next = _next
        self.init = _init
        self.taint = False

    def __repr__(self):
        return f"{self.var} {self.next} {self.init}"


class aag_And:
    def __init__(self, _lhs: int, _rhs0: int, _rhs1: int):
        self.lhs = _lhs
        self.rhs0 = _rhs0
        self.rhs1 = _rhs1
        self.taint = False

    def __repr__(self):
        return f"{self.lhs} {self.rhs0} {self.rhs1}"

class AAG:
    def __init__(self,header, inputs, latches, outputs, ands, bads, constraints, annotations):
        self.header=header
        self.inputs=inputs
        self.latches=latches
        self.outputs=outputs
        self.ands=ands
        self.bads=bads
        self.constraints=constraints
        self.annotations=annotations
        self.fanin=defaultdict(list)
        self.fanout=defaultdict(list)
        self.aag_and_map=dict()
        self.aag_latch_map=dict()
        self.property_ands= list()
        self.taint_input = list()
        self.taint_output = list()
        self.taint_header = copy.deepcopy(self.header)

    def __repr__(self):
        return (
                f"{self.header}\n"
                + '\n'.join(map(str, self.inputs)) + "\n"
                + '\n'.join(map(str, self.latches)) + "\n"
                + '\n'.join(map(str, self.outputs)) + "\n"
                + '\n'.join(map(str, self.bads)) + "\n"
                + '\n'.join(map(str, self.constraints)) + "\n"
                + '\n'.join(map(str, self.ands)) + "\n"
                + '\n '.join(self.annotations) + "\n"
        )
    def preprocess(self):
        for aag_and in self.ands:
            rhs0=aag_and.rhs0
            pos_rhs0=get_pos_index(rhs0)
            assert(pos_rhs0 % 2 == 0),f"rhs0={rhs0},pos_rhs0={pos_rhs0}"
            rhs1=aag_and.rhs1
            pos_rhs1=get_pos_index(rhs1)
            assert(pos_rhs1 % 2 == 0),f"rhs1={rhs1},pos_rhs1={pos_rhs1}"
            lhs=aag_and.lhs
            assert (lhs % 2 == 0)
            pos_lhs=lhs
            assert(pos_lhs != 0 or pos_lhs != 1)
            self.aag_and_map[pos_lhs]=aag_and
            self.fanin[pos_lhs].append(pos_rhs0)
            self.fanin[pos_lhs].append(pos_rhs1)
            self.fanout[pos_rhs0].append(pos_lhs)
            self.fanout[pos_rhs1].append(pos_lhs)
        for aag_latch in self.latches:
            var=aag_latch.var
            assert (var % 2 == 0)
            self.aag_latch_map[var]=aag_latch
            next = aag_latch.next
            pos_next=get_pos_index(next)
            self.fanin[var].append(pos_next)
            self.fanin[pos_next].append(var)
    def taint_aag(self):
        self.taint_header.inputs = 0
        self.taint_header.outputs = 0
        self.taint_header.latches = 0
        self.taint_header.ands = 0

        taint_queue = []
        candidate = []
        for and_gate in self.ands:
            if and_gate.rhs0 == 0 or and_gate.rhs0 == 1:
                # constant 0 / 1 is not belonged to design
                candidate.append(and_gate.lhs)
            if and_gate.rhs1 == 0 or and_gate.rhs1 == 1:
                # constant 0 / 1 is not belonged to design
                candidate.append(and_gate.lhs)
        for latch in self.latches:
            if latch.next == 0 or latch.next == 1:
                # constant 0 / 1 is not belonged to design
                candidate.append(latch.var)
        for bad in self.bads:
            candidate.append(get_pos_index(bad))
        for constraint in self.constraints:
            candidate.append(get_pos_index(constraint))
        total_and_latch = len(self.ands) + len(self.latches)
        taint_cnt = total_and_latch * 0.1
        for cur in candidate:
            if cur == 0 or cur == 1:
                # there is no fanin for constant 0 and 1
                continue
            if cur in self.aag_and_map.keys():
                and_gate = self.aag_and_map[cur]
                if and_gate.taint:
                    continue
                and_gate.taint = True
                self.taint_header.ands+=1
                taint_queue.extend(self.fanin[cur])
            elif cur in self.aag_latch_map.keys():
                latch = self.aag_latch_map[cur]
                if latch.taint:
                    continue
                latch.taint = True
                self.taint_header.latches+=1
                taint_queue.extend(self.fanin[cur])
        while (taint_queue and taint_cnt > 0):
            taint_cnt -=1
            cur = taint_queue.pop(0)
            if cur == 0 or cur == 1:
                # there is no fanin for constant 0 and 1
                continue
            if cur in self.aag_and_map.keys():
                and_gate = self.aag_and_map[cur]
                if and_gate.taint:
                    continue
                and_gate.taint = True
                self.taint_header.ands += 1
                taint_queue.extend(self.fanin[cur])
            elif cur in self.aag_latch_map.keys():
                latch = self.aag_latch_map[cur]
                if latch.taint:
                    continue
                latch.taint = True
                self.taint_header.latches += 1
                taint_queue.extend(self.fanin[cur])






    def save_to_file(self, filename):
        with open(filename, 'w') as f:
            print(str(self),file=f)  # Writes the string representation to the file
    def save_design_aag(self,filename):
        self.header.latches = self.header.latches -self.taint_header.latches
        self.header.ands = self.header.ands -self.taint_header.ands
        self.header.bads = 0
        self.header.constraints = 0
        with open(filename, 'w') as f:
            print(self.header, file=f)
            for input in self.inputs:
                print(input, file=f)
            for latch in self.latches:
                if not latch.taint:
                    print(latch, file=f)
            for output in self.outputs:
                print(output, file=f)
            for and_gate in self.ands:
                if not and_gate.taint:
                    print(and_gate, file=f)
            for ann in self.annotations:
                print(ann, file=f)


    def save_tainted_aag(self, filename):
        with open(filename, 'w') as f:
            print(self.taint_header, file=f)
            for latch in self.latches:
                if latch.taint:
                    print(latch, file=f)
            for bad in self.bads:
                print(bad, file=f)
            for constraint in self.constraints:
                print(constraint, file=f)
            for and_gate in self.ands:
                if and_gate.taint:
                    print(and_gate, file=f)
            for ann in self.annotations:
                print(ann, file=f)




def read_in(fileName: str):
    '''
    :param fileName:
    :return: inputs, latches, outputs, ands, bads, invariants, annotations
    '''
    inputs = list()
    outputs = list()
    bads = list()
    latches = list()
    ands = list()
    constraints = list()
    annotations = list()

    HEADER_PATTERN = re.compile("aag (\d+) (\d+) (\d+) (\d+) (\d+)(?: (\d+))?(?: (\d+))?\n")
    IO_PATTERN = re.compile("(\d+)\n")
    LATCH_PATTERN = re.compile("(\d+) (\d+)(?: (\d+))?\n")
    AND_PATTERN = re.compile("(\d+) (\d+) (\d+)\n")
    ANNOTATION_PATTERN = re.compile("\S+ (\S+)\n")

    with open(fileName, 'r') as f:
        head_line = f.readline()
        cont = re.match(HEADER_PATTERN, head_line)
        if cont is None:
            print("Don't support constraint, fairness, justice property yet")
            exit(1)

        header = Header(
            int(cont.group(1)),
            int(cont.group(2)),
            int(cont.group(3)),
            int(cont.group(4)),
            int(cont.group(5)),
            int(cont.group(6)) if cont.group(6) is not None else 0,
            int(cont.group(7)) if cont.group(7) is not None else 0
        )

        input_num = header.inputs
        output_num = header.outputs
        bad_num = header.bads
        latch_num = header.latches
        and_num = header.ands
        constraint_num = header.constraints

        for line in f.readlines():
            if input_num > 0:
                h = re.match(IO_PATTERN, line)
                if h:
                    # print("input node")
                    inputs.append(int(h.group(1)))
                    # print(str(h.group(1)))
                    input_num -= 1
            elif latch_num > 0:
                h = re.match(LATCH_PATTERN, line)
                if h:
                    # print("latches node")
                    if h.group(3) is None:
                        # print(h.groups())
                        latches.append(aag_Latch(int(h.group(1)), int(h.group(2)), 0))
                    else:
                        # print(h.groups())
                        latches.append(aag_Latch(int(h.group(1)), int(h.group(2)), int(h.group(3))))
                    latch_num -= 1
            elif output_num > 0:
                h = re.match(IO_PATTERN, line)
                if h:
                    # print("output node")
                    outputs.append(int(h.group(1)))
                    # print(str(h.group(1)))
                    output_num -= 1
            elif bad_num > 0:
                h = re.match(IO_PATTERN, line)
                if h:
                    # print("bad node")
                    bads.append(int(h.group(1)))
                    # print(str(h.group(1)))
                    bad_num -= 1
            elif constraint_num > 0:
                h = re.match(IO_PATTERN, line)
                if h:
                    # print("invariant node")
                    constraints.append(int(h.group(1)))
                    # print(str(h.group(1)))
                    constraint_num -= 1
            elif and_num > 0:
                h = re.match(AND_PATTERN, line)
                if h:
                    # print("and node")
                    # print(str(h.groups()))
                    ands.append(aag_And(int(h.group(1)), int(h.group(2)), int(h.group(3))))
                    and_num -= 1
                     #TODO: 现在需要dataset里面aag文件最后有一个空行，实际上这部分代码是有点问题的
            else:
                h = re.match(ANNOTATION_PATTERN, line)
                if h:
                    annotations.append(h.group(1))
        return AAG(header, inputs, latches, outputs, ands, bads, constraints, annotations)



def get_pos_index(var):
    if var == 1:
        return 1
    if var == 0:
        return 0
    if var % 2 == 0:
        return var
    else:
        return var - 1