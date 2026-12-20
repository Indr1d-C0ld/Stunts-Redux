import ghidra.app.script.GhidraScript;
public class Ritmo44 extends GhidraScript {
 public void run() throws Exception {
    var listing=currentProgram.getListing();
    for(String[] pair:new String[][]{{"1471:0460","1471:0530"},{"1471:46c0","1471:4765"}}){
        var op=listing.getInstructionBefore(toAddr(pair[0]));
        while(op!=null && op.getAddress().compareTo(toAddr(pair[1]))<0){
            println(op.getAddress()+" "+op);op=op.getNext();
        }
    }
    var it=currentProgram.getListing().getInstructions(true);
    while(it.hasNext()){
        var i=it.next();
        if(i.toString().matches(".*0x(9119|911d|95e0).*")){
            println(i.getAddress()+" "+i+" | "+i.getNext());
        }
    }
 }
}
