// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';

const github = 'https://github.com/unsigend/lumesql';

export default defineConfig({
	site: 'https://lumesql.yixiangqiu.dev',
	outDir: '../build/docs',
	integrations: [
		starlight({
			title: 'lumesql',
			description: 'A minimal SQL database engine written in modern C++.',
			logo: {
				light: './src/assets/logo-light.svg',
				dark: './src/assets/logo-dark.svg',
				replacesTitle: true,
			},
			favicon: '/favicon.svg',
			social: [{ icon: 'github', label: 'GitHub', href: github }],
			editLink: { baseUrl: `${github}/edit/main/docs/` },
			lastUpdated: true,
			customCss: [
				'@fontsource-variable/inter',
				'@fontsource-variable/fira-code',
				'./src/styles/custom.css',
			],
			expressiveCode: {
				themes: ['github-dark', 'github-light'],
				styleOverrides: {
					codeFontFamily: "'Fira Code Variable', ui-monospace, SFMono-Regular, Menlo, monospace",
					codeFontSize: '0.875rem',
					borderRadius: '0.5rem',
				},
			},
			sidebar: [
				{ label: 'Start here', items: [{ autogenerate: { directory: 'start' } }] },
				{ label: 'Usage', items: [{ autogenerate: { directory: 'usage' } }] },
				{ label: 'Internals', items: [{ autogenerate: { directory: 'internals' } }] },
				{ label: 'Project', items: [{ autogenerate: { directory: 'project' } }] },
			],
		}),
	],
});
