package com.infinity360.remote;

public final class RemoteProtocolTest {
    private static void require(boolean value) {
        if (!value) throw new AssertionError();
    }

    private static void invalid(Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected input rejection");
        } catch (IllegalArgumentException expected) {}
    }

    public static void main(String[] args) {
        require(RemoteProtocol.catalogCommand("tv", 16, "São").equals("tv/16/53c3a36f"));
        require(RemoteProtocol.catalogCommand("store", 0, "").equals("store/0/"));
        invalid(() -> RemoteProtocol.catalogCommand("games", 0, "é".repeat(33)));
        invalid(() -> RemoteProtocol.catalogCommand("games", -1, "abc"));
        invalid(() -> RemoteProtocol.catalogCommand("tv", 0, "a\nb"));
        invalid(() -> RemoteProtocol.catalogCommand("other", 0, ""));
        CatalogPages pages = new CatalogPages();
        pages.received(0, 1024); // Empty first page in a sparse catalogue
        pages.received(1024, 1031);
        pages.received(1031, -1);
        require(pages.number() == 3 && pages.previous() == 1024 && pages.next() == -1);
        pages.received(1024, 1031);
        require(pages.number() == 2 && pages.previous() == 0);
        pages.received(0, 16);
        require(pages.number() == 1 && pages.previous() == -1 && pages.next() == 16);
        pages.clear();
        require(pages.next() == -1 && pages.previous() == -1);
        require(RemoteProtocol.downloadsCommand(0).equals("downloads"));
        require(RemoteProtocol.downloadsCommand(56).equals("downloads/56"));
        for (int value : new int[]{-8, 1, 7, 64}) invalid(() -> RemoteProtocol.downloadsCommand(value));
        for (int total=0; total<=64; total++) {
            for (int offset=0; offset<64; offset+=8) {
                int first=offset;
                while (first>0 && first>=total) first-=8;
                int count=Math.min(8,total-first);
                require(RemoteProtocol.validDownloadPage(offset, first, count, total, first+8<total ? first+8 : -1, false));
            }
        }
        require(RemoteProtocol.validDownloadPage(0, 0, 8, 64, -1, true));
        require(!RemoteProtocol.validDownloadPage(8, 0, 8, 64, -1, true));
        require(!RemoteProtocol.validDownloadPage(0, 0, 8, 65, 8, false));
        require(!RemoteProtocol.validDownloadPage(0, 0, 9, 9, 8, false));
        require(!RemoteProtocol.validDownloadPage(8, 8, 8, 20, 8, false));
        System.out.println("Remote search, history, download cursors and legacy responses OK");
    }
}
