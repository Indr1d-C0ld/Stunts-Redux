import ghidra.app.script.GhidraScript;
public class Acquaplaning extends GhidraScript {
 public void run() throws Exception {
    var listing=currentProgram.getListing();
    for(String[] pair:new String[][]{{"1471:3980","1471:3a60"},{"1471:38c6","1471:3930"}}){
        var op=listing.getInstructionBefore(toAddr(pair[0]));
        while(op!=null && op.getAddress().compareTo(toAddr(pair[1]))<0){
            println(op.getAddress()+" "+op);op=op.getNext();
        }
    }
    var it=currentProgram.getListing().getInstructions(true);
    while(it.hasNext()){
        var i=it.next();
        if(i.toString().matches(".*0x(95d7|8f38|8f39).*")){
            println(i.getAddress()+" "+i+" | "+i.getNext());
        }
    }
 }
}
