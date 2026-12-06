import { expect, test } from 'bun:test';
import { LINK_OFFERED, LINK_OPENED, LINK_REFUSED, maybeGitHubPage, showLink } from './open-link';

const FULL_LIST = 'https://github.com/pRizz/Iron-Sights/blob/HEAD/WHATS_NEW.md';

function fixture(tab: { opener: unknown } | null | 'throws') {
    const opened: string[] = [];
    const offered: string[] = [];
    const open = (href: string) => {
        opened.push(href);
        if (tab === 'throws') throw new Error('no windows here');
        return tab;
    };
    return { opened, offered, open, offer: (href: string) => offered.push(href) };
}

test('a tab that opens is cut off from the page and nothing is offered', () => {
    const tab = { opener: {} as unknown };
    const page = fixture(tab);
    expect(showLink(FULL_LIST, page.open, page.offer)).toBe(LINK_OPENED);
    expect(page.opened).toEqual([FULL_LIST]);
    expect(page.offered).toEqual([]);
    expect(tab.opener).toBeNull();
});

test('a refused tab offers the address as a link', () => {
    const page = fixture(null);
    expect(showLink(FULL_LIST, page.open, page.offer)).toBe(LINK_OFFERED);
    expect(page.offered).toEqual([FULL_LIST]);
});

test('a browser that throws instead of refusing offers the link too', () => {
    const page = fixture('throws');
    expect(showLink(FULL_LIST, page.open, page.offer)).toBe(LINK_OFFERED);
    expect(page.offered).toEqual([FULL_LIST]);
});

test('a tab whose opener cannot be written still counts as opened', () => {
    const tab = Object.freeze({ opener: {} as unknown });
    const page = fixture(tab);
    expect(showLink(FULL_LIST, page.open, page.offer)).toBe(LINK_OPENED);
    expect(page.offered).toEqual([]);
});

test('only an https page on github.com is opened or offered', () => {
    const others = [
        'javascript:alert(1)',
        'http://github.com/pRizz/Iron-Sights',
        'https://github.com.example.com/pRizz/Iron-Sights',
        'https://example.com/https://github.com/',
        'https://user:secret@github.com/pRizz/Iron-Sights',
        'https://github.com:8443/pRizz/Iron-Sights',
        'data:text/html,hello',
        'not an address',
        '',
    ];
    for (const address of others) {
        const page = fixture({ opener: null });
        expect(showLink(address, page.open, page.offer)).toBe(LINK_REFUSED);
        expect(page.opened).toEqual([]);
        expect(page.offered).toEqual([]);
        expect(maybeGitHubPage(address)).toBeUndefined();
    }
    expect(maybeGitHubPage(FULL_LIST)?.href).toBe(FULL_LIST);
});
