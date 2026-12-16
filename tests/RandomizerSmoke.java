// Runs against the actual upstream release, not a mock randomizer.
import com.dabomstew.pkrandom.RandomSource;
import com.dabomstew.pkrandom.Settings;
import com.dabomstew.pkrandom.pokemon.ExpCurve;
import com.dabomstew.pkrandom.newgui.NewRandomizerGUI;
import java.awt.Component;
import java.awt.Container;
import java.awt.Robot;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.lang.reflect.Field;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import javax.imageio.ImageIO;
import javax.swing.*;

public class RandomizerSmoke {
    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static Object field(Object object, String name) throws Exception {
        Field f = NewRandomizerGUI.class.getDeclaredField(name);
        f.setAccessible(true);
        return f.get(object);
    }

    public static void main(String[] args) throws Exception {
        RandomSource.seed(123456789L);
        int[] first = new int[128];
        for (int i = 0; i < first.length; i++) first[i] = RandomSource.nextInt();
        RandomSource.seed(123456789L);
        for (int value : first) require(value == RandomSource.nextInt(), "Seed is not reproducible");

        Settings settings = new Settings();
        settings.setRomName("Denimulator3 smoke");
        settings.setSelectedEXPCurve(ExpCurve.MEDIUM_FAST);
        settings.setCustomStarters(new int[]{1, 4, 7});
        settings.setRandomizeTrainerNames(true);
        settings.setRandomizeMovePowers(true);
        settings.setRandomizeWildPokemonHeldItems(true);
        settings.setRandomizeStartersHeldItems(true);
        String encoded = settings.toString();
        require(encoded.equals(Settings.fromString(encoded).toString()), "Settings string round trip failed");
        File saved = Files.createTempFile("denimulator-settings-", ".rnqs").toFile();
        try {
            try (FileOutputStream stream = new FileOutputStream(saved)) { settings.write(stream); }
            try (FileInputStream stream = new FileInputStream(saved)) {
                require(Settings.read(stream).toString().equals(encoded), "Settings file round trip failed");
            }
        } finally { saved.delete(); }
        System.out.println("PASS: original engine seed and settings string/file round trips");

        if (args.length > 0 && args[0].equals("--gui")) {
            final JFrame[] shown = new JFrame[1];
            SwingUtilities.invokeAndWait(() -> {
                try {
                    JFrame frame = new JFrame();
                    Field frameField = NewRandomizerGUI.class.getDeclaredField("frame");
                    frameField.setAccessible(true);
                    frameField.set(null, frame);
                    Field launcher = NewRandomizerGUI.class.getDeclaredField("usedLauncher");
                    launcher.setAccessible(true);
                    launcher.set(null, true);
                    NewRandomizerGUI gui = new NewRandomizerGUI();
                    frame.setContentPane((Container)field(gui, "mainPanel"));
                    frame.pack();
                    frame.setVisible(true);
                    shown[0] = frame;
                    JTabbedPane tabs = (JTabbedPane)field(gui, "tabbedPane1");
                    require(tabs.getTabCount() == 8, "Missing upstream feature tabs");
                    List<String> titles = new ArrayList<>();
                    for (int i = 0; i < tabs.getTabCount(); i++) titles.add(tabs.getTitleAt(i));
                    System.out.println("Feature tabs: " + titles);
                    JPopupMenu menu = (JPopupMenu)field(gui, "settingsMenu");
                    require(menu.getComponentCount() >= 6, "Missing upstream settings menu entries");
                    for (Component component : menu.getComponents()) {
                        if (component instanceof JMenuItem) System.out.println("Menu: " + ((JMenuItem)component).getText());
                    }
                    require(field(gui, "premadeSeedButton") instanceof JButton, "Missing preset seed UI");
                    require(field(gui, "loadSettingsButton") instanceof JButton, "Missing load settings UI");
                    require(field(gui, "saveSettingsButton") instanceof JButton, "Missing save settings UI");
                } catch (Exception exception) { throw new RuntimeException(exception); }
            });
            Robot robot = new Robot();
            robot.waitForIdle();
            if (args.length > 1) ImageIO.write(robot.createScreenCapture(shown[0].getBounds()), "png", new File(args[1]));
            SwingUtilities.invokeAndWait(() -> shown[0].dispose());
            System.out.println("PASS: complete original GUI constructed with 8 tabs and extra menus");
        }
        System.exit(0);
    }
}
