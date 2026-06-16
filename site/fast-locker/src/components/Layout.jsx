import { useLocation } from 'react-router-dom';
import Navbar from './Navbar';

function Layout({ children }) {
  const { pathname } = useLocation();
  const isAdminPage = pathname.startsWith('/admin');
  const isAuthPage = pathname === '/login' || pathname === '/cadastro';

  return (
    <div
      className={[
        'app-shell',
        isAdminPage ? 'app-shell--admin' : '',
        isAuthPage ? 'app-shell--auth' : '',
      ].join(' ').trim()}
    >
      {!isAuthPage && <Navbar />}

      <main className="app-main">
        {children}
      </main>
    </div>
  );
}

export default Layout;
