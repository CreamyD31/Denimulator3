// GPL-3.0-or-later. Native Denimulator3 frontend adapter; upstream JAR is unchanged.
import com.dabomstew.pkrandom.*;
import com.dabomstew.pkrandom.pokemon.*;
import com.dabomstew.pkrandom.romhandlers.*;
import java.io.*;
import java.lang.reflect.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class RandomizerBridge {
    private static final Properties labels = new Properties();
    private static final Set<String> INTERNAL = Set.of("customNames", "romName", "updatedFromOldVersion",
        "blockBrokenMoves", "updateMovesLegacy", "trainersEnforceDistribution", "trainersEnforceMainPlaythrough");
    static {
        try (Reader r = new InputStreamReader(RandomizerBridge.class.getResourceAsStream("/randomizer_de.properties"), StandardCharsets.UTF_8)) {
            labels.load(r);
        } catch (Exception e) { throw new ExceptionInInitializerError(e); }
    }
    private static List<Field> fields() {
        List<Field> result = new ArrayList<>();
        for (Field f : Settings.class.getDeclaredFields()) {
            if (Modifier.isStatic(f.getModifiers()) || INTERNAL.contains(f.getName())) continue;
            if (!labels.containsKey(f.getName())) throw new IllegalStateException("Missing translation: " + f.getName());
            f.setAccessible(true);
            result.add(f);
        }
        return result;
    }
    private static Settings defaults() {
        Settings s = new Settings();
        s.setRomName("Denimulator3");
        s.setSelectedEXPCurve(ExpCurve.MEDIUM_FAST);
        s.setCustomStarters(new int[]{1, 4, 7});
        s.setCurrentRestrictions(new GenRestrictions(255));
        s.setUpdateBaseStatsToGeneration(8);
        s.setUpdateMovesToGeneration(8);
        return s;
    }
    private static String[] spec(Field f) { return labels.getProperty(f.getName()).split("\\|", -1); }
    private static Map<String,Object> values(Settings s) throws Exception {
        Map<String,Object> result = new LinkedHashMap<>();
        for (Field f : fields()) {
            Object v = f.get(s);
            if (v instanceof GenRestrictions) v = ((GenRestrictions)v).toInt();
            if (v instanceof int[]) v = ((int[])v)[0] + "," + ((int[])v)[1] + "," + ((int[])v)[2];
            if (v instanceof Enum<?>) v = ((Enum<?>)v).name();
            result.put(f.getName(), v == null ? "0" : v.toString());
        }
        return result;
    }
    @SuppressWarnings({"unchecked", "rawtypes"})
    private static Settings settings(Properties request) throws Exception {
        Settings s = defaults();
        Map<String,Field> known = new HashMap<>();
        for (Field f : fields()) known.put(f.getName(), f);
        for (String key : request.stringPropertyNames()) {
            if (!key.startsWith("setting.")) continue;
            String name = key.substring(8), value = request.getProperty(key);
            Field f = known.get(name);
            if (f == null) throw new IllegalArgumentException("Unbekannte Option: " + name);
            Class<?> type = f.getType();
            if (type == boolean.class) {
                if (!value.equals("true") && !value.equals("false")) throw new IllegalArgumentException(name);
                f.setBoolean(s, Boolean.parseBoolean(value));
            } else if (type == int.class || type == GenRestrictions.class) {
                int n = Integer.parseInt(value);
                String[] definition = spec(f);
                int min = Integer.parseInt(definition[3]), max = Integer.parseInt(definition[4]);
                if (n < min || n > max) throw new IllegalArgumentException("Wert außerhalb des Bereichs: " + name);
                f.set(s, type == GenRestrictions.class ? new GenRestrictions(n) : n);
            } else if (type == int[].class) {
                String[] parts = value.split(",", -1);
                if (parts.length != 3) throw new IllegalArgumentException("Drei Starter erforderlich");
                int[] starters = new int[3];
                for (int i=0;i<3;i++) {
                    starters[i] = Integer.parseInt(parts[i]);
                    if (starters[i] < 1 || starters[i] > 10000) throw new IllegalArgumentException("Ungültiger Starter");
                }
                f.set(s, starters);
            } else if (type.isEnum()) f.set(s, Enum.valueOf((Class)type, value));
            else throw new IllegalArgumentException("Unsupported option type: " + name);
        }
        if (s.isLimitPokemon() && s.getCurrentRestrictions().nothingSelected())
            throw new IllegalArgumentException("Mindestens eine Pokémon-Generation auswählen.");
        return s;
    }
    private static List<Object> schema() throws Exception {
        List<Object> result = new ArrayList<>();
        for (Field f : fields()) {
            String[] d = spec(f);
            Map<String,Object> item = new LinkedHashMap<>();
            item.put("key",f.getName()); item.put("tab",d[0]); item.put("group",d[1]); item.put("label",d[2]);
            item.put("help", d.length > 5 && !d[5].isBlank() ? d[5] : labels.getProperty("help."+d[1].replace(' ','_'), ""));
            Class<?> t = f.getType();
            String kind = t == boolean.class ? "bool" : t.isEnum() ? "enum" : t == int[].class ? "starters" : "int";
            if (f.getName().equals("currentRestrictions") || f.getName().equals("currentMiscTweaks")) kind="flags";
            item.put("type",kind);
            if (t == int.class || t == GenRestrictions.class) {
                item.put("min",Integer.parseInt(d[3])); item.put("max",Integer.parseInt(d[4]));
            }
            List<Object> choices = new ArrayList<>();
            if (t.isEnum()) for (Object e : t.getEnumConstants()) {
                String name=((Enum<?>)e).name();
                String label=labels.getProperty("enum."+name);
                if (label==null) throw new IllegalStateException("Missing enum label: "+name);
                choices.add(Map.of("value",name,"label",label));
            }
            if (f.getName().equals("currentRestrictions")) {
                for (int i=0;i<7;i++) choices.add(Map.of("value",1<<i,"label","Generation "+(i+1)));
                choices.add(Map.of("value",128,"label","Entwicklungsverwandte einschließen"));
            }
            if (f.getName().equals("currentMiscTweaks")) for (MiscTweak tweak : MiscTweak.allTweaks) {
                String label=labels.getProperty("tweak."+tweak.getValue());
                if (label==null) throw new IllegalStateException("Missing tweak label: "+tweak.getValue());
                choices.add(Map.of("value",tweak.getValue(),"label",label));
            }
            item.put("choices",choices); result.add(item);
        }
        return result;
    }
    private static RomHandler load(Properties request) throws Exception {
        String filename=Path.of(request.getProperty("source","")).toRealPath().toString();
        RomHandler.Factory[] factories={new Gen6RomHandler.Factory(),new Gen7RomHandler.Factory()};
        for (RomHandler.Factory factory:factories) if (factory.isLoadable(filename)) {
            RomHandler handler=factory.create(RandomSource.instance());
            if (!handler.loadRom(filename)) throw new IOException("ROM konnte nicht geladen werden.");
            String update=request.getProperty("update","");
            if (!update.isBlank()) handler.loadGameUpdate(Path.of(update).toRealPath().toString());
            return handler;
        }
        throw new IOException("Keine unterstützte, entschlüsselte Pokémon-3DS-ROM erkannt.");
    }
    private static Map<String,Object> response(Settings s) throws Exception {
        Map<String,Object> result=new LinkedHashMap<>();
        result.put("values",values(s)); result.put("settingsString",Version.VERSION+s.toString());
        return result;
    }
    private static void writeSettings(Settings s,Path path) throws Exception {
        try (FileOutputStream stream=new FileOutputStream(path.toFile())) { s.write(stream); }
    }
    private static Map<String,Object> execute(String operation,Properties request) throws Exception {
        Settings s=settings(request);
        if (operation.equals("schema")) {
            Map<String,Object> result=response(s); result.put("schema",schema()); return result;
        }
        if (operation.equals("import")) {
            if (!request.getProperty("settingsString","").isBlank()) {
                String text=request.getProperty("settingsString").trim();
                if (!text.startsWith(Integer.toString(Version.VERSION))) throw new IOException("Einstellungsstring benötigt Version "+Version.VERSION);
                s=Settings.fromString(text.substring(Integer.toString(Version.VERSION).length()));
            } else try (FileInputStream in=new FileInputStream(request.getProperty("settingsFile"))) { s=Settings.read(in); }
            return response(s);
        }
        if (operation.equals("export")) { writeSettings(s,Path.of(request.getProperty("settingsFile"))); return response(s); }
        if (operation.equals("inspect")) {
            RomHandler handler=load(request);
            s.setRomName(handler.getROMName());
            s.tweakForRom(handler);
            Map<String,Object> result=response(s);
            result.put("romName",handler.getROMName()); result.put("generation",handler.generationOfPokemon());
            result.put("tweaks",handler.miscTweaksAvailable()); result.put("tutors",handler.hasMoveTutors());
            result.put("shops",handler.hasShopRandomization());
            List<Object> pokemon=new ArrayList<>();
            List<Pokemon> all=handler.hasStarterAltFormes()?handler.getPokemonInclFormes():handler.getPokemon();
            for(int i=1;i<all.size();i++) if(all.get(i)!=null) pokemon.add(Map.of("id",i,"name",all.get(i).fullName()));
            result.put("pokemon",pokemon); return result;
        }
        if (operation.equals("run")) {
            Path source=Path.of(request.getProperty("source")).toRealPath();
            Path destination=Path.of(request.getProperty("output")).toAbsolutePath().normalize();
            Path parent=destination.getParent().toRealPath();
            destination=parent.resolve(destination.getFileName());
            if (Files.exists(destination) || destination.equals(source)) throw new IOException("Bitte einen neuen, noch nicht vorhandenen Ausgabenamen wählen.");
            if (Files.exists(Path.of(destination+".rnqs")) || Files.exists(Path.of(destination+".log"))) throw new IOException("Zu diesem Namen gibt es bereits Einstellungen oder ein Protokoll.");
            boolean directory=Boolean.parseBoolean(request.getProperty("directory","false"));
            if (!request.getProperty("update","").isBlank() && !directory) throw new IOException("Mit Spielupdate muss die Ausgabe als LayeredFS-Ordner erfolgen.");
            if (!directory && !destination.toString().toLowerCase(Locale.ROOT).endsWith(".cxi")) throw new IOException("Dateiausgabe muss auf .cxi enden.");
            long seed=request.getProperty("seed","").isBlank()?RandomSource.pickSeed():Long.parseLong(request.getProperty("seed"));
            if(seed<0) throw new IllegalArgumentException("Seed muss positiv sein.");
            RomHandler handler=load(request);
            s.setRomName(handler.getROMName());
            Map<String,Object> requested=values(s);
            s.tweakForRom(handler);
            String custom=request.getProperty("customNames","");
            if(!custom.isBlank()) try(InputStream in=Files.newInputStream(Path.of(custom))) {s.setCustomNames(new CustomNamesSet(in));}
            else s.setCustomNames(FileFunctions.getCustomNames());
            Path temp=Files.createTempDirectory(parent,".denimulator-randomizer-");
            Path staged=temp.resolve(directory?"romfs-output":"output.cxi");
            try {
                try(PrintStream log=new PrintStream(Files.newOutputStream(temp.resolve("output.log")),false,StandardCharsets.UTF_8)) {
                    new Randomizer(s,handler,ResourceBundle.getBundle("com/dabomstew/pkrandom/newgui/Bundle"),directory).randomize(staged.toString(),log,seed);
                }
                if(!Files.exists(staged)) throw new IOException("Die Engine hat keine Ausgabe erzeugt.");
                writeSettings(s,temp.resolve("output.rnqs"));
                Files.move(staged,destination);
                Files.move(temp.resolve("output.rnqs"),Path.of(destination+".rnqs"));
                Files.move(temp.resolve("output.log"),Path.of(destination+".log"));
            } finally {
                try(java.util.stream.Stream<Path> paths=Files.walk(temp)) {
                    for(Path p:paths.sorted(Comparator.reverseOrder()).toList()) Files.deleteIfExists(p);
                }
            }
            Map<String,Object> result=response(s);
            result.put("seed",Long.toString(seed)); result.put("output",destination.toString());
            List<Object> adjusted=new ArrayList<>();
            for(Map.Entry<String,Object> entry:values(s).entrySet()) if(!Objects.equals(entry.getValue(),requested.get(entry.getKey()))) adjusted.add(entry.getKey());
            result.put("adjusted",adjusted); return result;
        }
        throw new IllegalArgumentException("Unbekannter Befehl: "+operation);
    }
    // Values cross the process boundary as UTF-8/base64, never shell commands.
    public static void main(String[] args) throws Exception {
        if(args.length!=3) throw new IllegalArgumentException("operation request.properties response.json");
        Map<String,Object> result;
        try {
            Properties encoded=new Properties(), request=new Properties();
            try(Reader in=Files.newBufferedReader(Path.of(args[1]),StandardCharsets.UTF_8)){encoded.load(in);}
            for(String key:encoded.stringPropertyNames()) request.setProperty(key,new String(Base64.getDecoder().decode(encoded.getProperty(key)),StandardCharsets.UTF_8));
            result=execute(args[0],request); result.put("ok",true);
        } catch(Exception error) {
            error.printStackTrace(); result=new LinkedHashMap<>(); result.put("ok",false);
            result.put("error",error.getMessage()==null?error.toString():error.getMessage());
        }
        Path output=Path.of(args[2]), temporary=Path.of(args[2]+".tmp");
        Files.writeString(temporary,json(result),StandardCharsets.UTF_8);
        Files.move(temporary,output,StandardCopyOption.REPLACE_EXISTING);
    }
    private static String json(Object value) {
        if(value==null) return "null";
        if(value instanceof Number || value instanceof Boolean) return value.toString();
        if(value instanceof Map<?,?>) {
            List<String> entries=new ArrayList<>();
            for(Map.Entry<?,?> entry:((Map<?,?>)value).entrySet()) entries.add(json(entry.getKey().toString())+":"+json(entry.getValue()));
            return "{"+String.join(",",entries)+"}";
        }
        if(value instanceof Iterable<?>) {
            List<String> entries=new ArrayList<>(); for(Object entry:(Iterable<?>)value) entries.add(json(entry));
            return "["+String.join(",",entries)+"]";
        }
        StringBuilder text=new StringBuilder("\"");
        for(char c:value.toString().toCharArray()) {
            if(c=='"' || c=='\\') text.append('\\').append(c);
            else if(c<32) text.append(String.format("\\u%04x",(int)c));
            else text.append(c);
        }
        return text.append('"').toString();
    }
}
